
#ifndef PROCINFO_H
#define PROCINFO_H

// SmartOS: information about a process.
struct procinfo {
  int pid;
  int ppid;
  int state;
  char name[16];
};

#endif

