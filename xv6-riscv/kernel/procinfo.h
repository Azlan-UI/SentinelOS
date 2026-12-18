#ifndef PROCINFO_H
#define PROCINFO_H

// SmartOS: process lifecycle events.
enum procevent {
  EVENT_CREATED,
  EVENT_READY,
  EVENT_RUNNING,
  EVENT_SLEEPING,
  EVENT_EXITED
};

#define MAX_PROC_EVENTS 16

// SmartOS scheduler policies.
#define SCHED_BASELINE 0
#define SCHED_PRIORITY 1

// Information about a process-table entry.
struct procinfo {
  int pid;
  int ppid;
  int state;
  int priority;
  char name[16];
};

// Information about one process lifecycle event.
struct proceventinfo {
  int pid;
  int event;
};

#endif
