# SentinelOS system call reference

Numbers 1–22 are the original xv6 system calls. SentinelOS adds 23–45.
Prototypes are declared in `xv6-riscv/user/user.h`. The shared structs
are in `kernel/procinfo.h` and `kernel/resourceinfo.h`.

Unless noted otherwise, a call returns `-1` on invalid arguments.

## Process monitoring

| # | Call | Returns |
|---|---|---|
| 23 | `int getprocesscount(void)` | Number of process-table slots in use |
| 24 | `int getprocinfo(int slot, struct procinfo *info)` | `1` and fills `info` (pid, ppid, state, priority, name, waiting/running/turnaround ticks); `0` if the slot is unused |
| 25 | `int getprocevent(int slot, int n, struct proceventinfo *info)` | `1` and the `n`th lifecycle event of the process in `slot`; `0` if there is no such event |

Lifecycle events are `CREATED`, `READY`, `RUNNING`, `SLEEPING`,
`EXITED` and `KILL_REQUESTED`. Each process keeps up to 16. When the
buffer is full the oldest are dropped, but `CREATED` is always kept.

## Scheduling

| # | Call | Returns |
|---|---|---|
| 26 | `int setpriority(int pid, int priority)` | `0`; `-1` if `priority` is outside 0–10 or `pid` does not exist |
| 27 | `int setschedpolicy(int policy)` | `0`; policy `0` = baseline round robin, `1` = priority with aging |
| 28 | `int getschedstats(struct schedstats *s)` | `0` and fills the active policy, dispatches, context switches, timer ticks, completed processes, and total waiting and turnaround ticks |

## Mutexes

| # | Call | Returns |
|---|---|---|
| 29 | `int mutex_create(void)` | A handle; `-1` if all 32 mutexes are in use |
| 30 | `int mutex_lock(int h)` | `0` once acquired (sleeps while it is held by another process); `-1` for a bad handle, a recursive lock, or if the caller was killed |
| 31 | `int mutex_unlock(int h)` | `0`; `-1` if the caller is not the owner |
| 32 | `int mutex_destroy(int h)` | `0`; `-1` if the mutex is locked or has waiters |

## Semaphores

| # | Call | Returns |
|---|---|---|
| 33 | `int sem_create(int initial, int maximum)` | A handle; `-1` unless `0 <= initial <= maximum` and `maximum > 0` |
| 34 | `int sem_wait(int h)` | `0` after decrementing (sleeps while the value is 0) |
| 35 | `int sem_post(int h)` | `0` after incrementing and waking waiters; `-1` if already at `maximum` |
| 36 | `int sem_destroy(int h)` | `0`; `-1` if processes are waiting |

## Resource manager and deadlock handling

| # | Call | Returns |
|---|---|---|
| 37 | `int resource_create(int total)` | A resource ID (0–7) with `total` instances |
| 38 | `int resource_request(int id, int units)` | `0` when granted. In `NORMAL` mode it may block. `-1` if prevention or avoidance rejects the request |
| 39 | `int resource_release(int id, int units)` | `0`; `-1` if releasing more than is held |
| 40 | `int resource_setmax(int id, int maximum)` | `0`; declares the caller's maximum claim, used by Banker's algorithm |
| 41 | `int resource_setmode(int mode)` | `0`; `0` = NORMAL, `1` = PREVENTION, `2` = AVOIDANCE |
| 42 | `int resource_detect(struct deadlock_info *info)` | The number of deadlocked processes; their PIDs are in `info` |
| 43 | `int resource_getstate(struct resource_state *s)` | `0`; Total, Available, Allocation, Maximum, Need and Request for the caller |
| 44 | `int resource_safety(struct banker_safety_info *info)` | `0`; `info.safe` and the safe sequence of PIDs |
| 45 | `int resource_getprocess(int slot, struct resource_process_state *s)` | `0`; per-process matrices (`pid == 0` if the slot is unused) |

When a process exits, the kernel automatically releases its mutexes
and resource allocations.
