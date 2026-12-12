#include "kernel/types.h"
#include "user/user.h"

void thread_init(void);
int thread_create(void (*fn)(void *), void *arg);
void thread_yield(void);
int thread_join(int tid);
int thread_self(void);

struct mutex {
  int locked;
};

void mutex_lock(struct mutex *m);
void mutex_unlock(struct mutex *m);

static struct mutex lock;
static int total;

static void
worker(void *arg)
{
  int *seen = arg;
  *seen = thread_self();

  mutex_lock(&lock);
  int old = total;
  thread_yield();
  total = old + 1;
  mutex_unlock(&lock);
}

int
main(void)
{
  int seen_a = 0;
  int seen_b = 0;

  thread_init();
  int a = thread_create(worker, &seen_a);
  int b = thread_create(worker, &seen_b);

  if (a != 1 || b != 2 || seen_a != 0 || seen_b != 0 ||
      thread_join(a) != 0 || thread_join(b) != 0 ||
      seen_a != a || seen_b != b || total != 2) {
    printf("uthread test failed\n");
    exit(1);
  }

  printf("uthread test passed\n");
  exit(0);
}