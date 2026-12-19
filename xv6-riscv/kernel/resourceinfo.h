#ifndef RESOURCEINFO_H
#define RESOURCEINFO_H

#define NRESOURCE 8
#define NRESOURCEPROC 64

#define RESOURCE_NORMAL 0
#define RESOURCE_PREVENTION 1
#define RESOURCE_AVOIDANCE 2

struct deadlock_info {
  int count;
  int pids[NRESOURCEPROC];
  int available[NRESOURCE];
  int total[NRESOURCE];
};

struct banker_safety_info {
  int safe;
  int count;
  int sequence[NRESOURCEPROC];
};

#endif
