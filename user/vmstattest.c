#include "kernel/types.h"
#include "kernel/vmstat.h"
#include "user/user.h"

int
main(void)
{
  struct vmstat before, after;

  char *page = sbrklazy(4096);
  if (page == (char *)-1 || vmstat(&before) < 0) {
    printf("vmstat test: setup failed\n");
    exit(1);
  }

  *(volatile char *)page = 1;

  if (vmstat(&after) < 0 ||
      after.resident != before.resident + 1 ||
      after.lazy + 1 != before.lazy ||
      after.resident + after.lazy != (after.sz + 4095) / 4096) {
    printf("vmstat test: unexpected page counts\n");
    exit(1);
  }

  printf("vmstat test passed\n");
  exit(0);
}