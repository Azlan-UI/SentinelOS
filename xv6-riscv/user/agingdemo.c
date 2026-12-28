// Show priority aging: a priority-0 process competes with a
// priority-10 process, and both still get CPU time.
// Boot with CPUS=1, otherwise each process gets its own CPU.

#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/procinfo.h"
#include "user/user.h"

#define SAMPLES      3
#define SAMPLE_TICKS 110 // longer than the 100 ticks needed for a +10 boost

// Start a child that uses the CPU until it is killed.
static int
spin(int priority)
{
  int pid = fork();

  if (pid == 0) {
    if (setpriority(getpid(), priority) < 0)
      exit(1);
    while (1)
      ;
  }

  return pid;
}

int
main(void)
{
  struct procinfo info;
  int low, high;

  // Aging only applies to the priority scheduler.
  if (setschedpolicy(SCHED_PRIORITY) < 0 || setpriority(getpid(), 10) < 0) {
    printf("agingdemo: setup failed\n");
    exit(1);
  }

  low = spin(0);
  high = spin(10);

  if (low < 0 || high < 0) {
    printf("agingdemo: fork failed\n");
    if (low > 0)
      kill(low);
    if (high > 0)
      kill(high);
    exit(1);
  }

  printf("SAMPLE PID PRIO WAIT RUN\n");

  for (int s = 1; s <= SAMPLES; s++) {
    pause(SAMPLE_TICKS);

    for (int i = 0; i < NPROC; i++)
      if (getprocinfo(i, &info) == 1 && (info.pid == low || info.pid == high))
        printf("%d      %d   %d    %lu  %lu\n", s, info.pid, info.priority,
               info.waiting_ticks, info.running_ticks);
  }

  kill(low);
  kill(high);
  wait(0);
  wait(0);
  exit(0);
}
