#include "kernel/types.h"
#include "user/user.h"

#define MAX_THREADS 8
#define STACK_SIZE 8192

struct context {
  uint64 ra;
  uint64 sp;
  uint64 s[12];
};

extern void thread_switch(struct context *old, struct context *new);
void thread_exit(void) __attribute__((noreturn));

enum thread_state {
  FREE,
  RUNNABLE,
  EXITED
};

struct thread {
  struct context context;
  enum thread_state state;
  void (*fn)(void *);
  void *arg;
};

static struct thread threads[MAX_THREADS];
static char stacks[MAX_THREADS - 1][STACK_SIZE] __attribute__((aligned(16)));
static int current;

static void
thread_start(void)
{
  struct thread *thread = &threads[current];

  thread->fn(thread->arg);
  thread_exit();
}

void
thread_init(void)
{
  current = 0;
  threads[0].state = RUNNABLE;
}

int
thread_create(void (*fn)(void *), void *arg)
{
  for (int id = 1; id < MAX_THREADS; id++) {
    struct thread *thread = &threads[id];
    if (thread->state != FREE)
      continue;

    memset(&thread->context, 0, sizeof(thread->context));
    thread->context.ra = (uint64)thread_start;
    thread->context.sp = (uint64)(stacks[id - 1] + STACK_SIZE);
    thread->fn = fn;
    thread->arg = arg;
    thread->state = RUNNABLE;
    return id;
  }

  return -1;
}

void
thread_yield(void)
{
  int old = current;

  for (int offset = 1; offset < MAX_THREADS; offset++) {
    int next = (old + offset) % MAX_THREADS;
    if (threads[next].state != RUNNABLE)
      continue;

    current = next;
    thread_switch(&threads[old].context, &threads[next].context);
    return;
  }
}

void
thread_exit(void)
{
  threads[current].state = EXITED;
  thread_yield();
  exit(0);
}

int
thread_join(int tid)
{
  if (tid < 0 || tid >= MAX_THREADS || tid == current)
    return -1;

  while (threads[tid].state == RUNNABLE)
    thread_yield();

  if (threads[tid].state != EXITED)
    return -1;

  threads[tid].state = FREE;
  return 0;
}

int
thread_self(void)
{
  return current;
}

struct mutex {
  int locked;
};

void
mutex_lock(struct mutex *m)
{
  while (__sync_lock_test_and_set(&m->locked, 1))
    thread_yield();
}

void
mutex_unlock(struct mutex *m)
{
  __sync_lock_release(&m->locked);
}