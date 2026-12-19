
#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"
#include "resourceinfo.h"

struct resource_type {
  int used;
  int total;
  int available;
};

struct resource_process {
  int used;
  int pid;
  int allocation[NRESOURCE];
  int request[NRESOURCE];
};

static struct resource_type resources[NRESOURCE];
static struct resource_process processes[NPROC];
static struct spinlock resource_lock;
static int resource_changed;

// Caller must hold resource_lock.
static struct resource_process *
find_process(int pid, int create)
{
  int free_slot = -1;

  for (int i = 0; i < NPROC; i++) {
    if (processes[i].used && processes[i].pid == pid)
      return &processes[i];

    if (!processes[i].used && free_slot < 0)
      free_slot = i;
  }

  if (!create || free_slot < 0)
    return 0;

  struct resource_process *p = &processes[free_slot];
  memset(p, 0, sizeof(*p));
  p->used = 1;
  p->pid = pid;
  return p;
}

void
resourceinit(void)
{
  initlock(&resource_lock, "resource");

  memset(resources, 0, sizeof(resources));
  memset(processes, 0, sizeof(processes));

  resource_changed = 0;
}

// Create a resource type. The returned ID is its table index.
int
resource_create(int total)
{
  if (total <= 0)
    return -1;

  acquire(&resource_lock);

  for (int i = 0; i < NRESOURCE; i++) {
    if (!resources[i].used) {
      resources[i].used = 1;
      resources[i].total = total;
      resources[i].available = total;

      release(&resource_lock);
      return i;
    }
  }

  release(&resource_lock);
  return -1;
}

// Request resource instances. Normal mode can block.
int
resource_request(int id, int units)
{
  struct proc *current = myproc();
  struct resource_process *p;

  if (id < 0 || id >= NRESOURCE || units <= 0)
    return -1;

  acquire(&resource_lock);

  if (!resources[id].used) {
    release(&resource_lock);
    return -1;
  }

  p = find_process(current->pid, 1);

  if (p == 0) {
    release(&resource_lock);
    return -1;
  }

  if (units > resources[id].total ||
      units > resources[id].total - p->allocation[id]) {
    release(&resource_lock);
    return -1;
  }

  p->request[id] = units;

  while (resources[id].available < units) {
    if (killed(current)) {
      p->request[id] = 0;
      release(&resource_lock);
      return -1;
    }

    sleep(&resource_changed, &resource_lock);

  }

  if (killed(current)) {
    p->request[id] = 0;
    release(&resource_lock);
    return -1;
  }

  resources[id].available -= units;
  p->allocation[id] += units;
  p->request[id] = 0;

  release(&resource_lock);
  return 0;
}

// Release resource instances held by the current process.
int
resource_release(int id, int units)
{
  struct resource_process *p;

  if (id < 0 || id >= NRESOURCE || units <= 0)
    return -1;

  acquire(&resource_lock);

  p = find_process(myproc()->pid, 0);

  if (p == 0 || !resources[id].used ||
      units > p->allocation[id]) {
    release(&resource_lock);
    return -1;
  }

  p->allocation[id] -= units;
  resources[id].available += units;

  wakeup(&resource_changed);

  release(&resource_lock);
  return 0;
}

// Return every resource held by an exiting process.
void
resource_release_process(struct proc *procptr)
{
  struct resource_process *p;

  acquire(&resource_lock);

  p = find_process(procptr->pid, 0);

  if (p != 0) {
    for (int r = 0; r < NRESOURCE; r++) {
      resources[r].available += p->allocation[r];
    }

    memset(p, 0, sizeof(*p));
    wakeup(&resource_changed);
  }

  release(&resource_lock);
}
