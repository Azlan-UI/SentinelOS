# SentinelOS

**A process-aware xv6 kernel with priority scheduling, synchronization primitives and deadlock management.**

SentinelOS is an operating systems course project built on top of
[MIT xv6](https://github.com/mit-pdos/xv6-riscv), a small Unix-like
teaching kernel for RISC-V. We modified the kernel itself, adding new
system calls, scheduler logic and kernel subsystems. Each feature comes
with a user program that demonstrates and tests it.

> The project was first developed under the working name **SmartOS**.
> The interactive shell keeps its original command name, `smartsh`.

---

## Features

| Area | What SentinelOS adds | OS concepts |
|---|---|---|
| **Process monitoring** | `ps`, process count, per-process lifecycle history (`events`) | PCB, process states, lifecycle |
| **CPU scheduling** | Priority round-robin scheduler, switchable at run time; **aging** to prevent starvation; waiting / running / turnaround statistics | Preemptive scheduling, priority, starvation, scheduling metrics |
| **Synchronization** | Kernel **mutexes** and **counting/binary semaphores**, exposed as system calls; atomic `sleep(chan, lock)` | Critical sections, mutual exclusion, P/V, lost wakeups |
| **Classic problems** | Producer–consumer, readers–writers, dining philosophers, printer spooler, bank transfers, race condition | Bounded buffer, reader preference, resource ordering |
| **Deadlock** | Kernel resource manager with **detection**, **prevention** (resource ordering) and **avoidance** (Banker's algorithm) | Coffman conditions, safe state, safe sequence |
| **Recovery** | Victim selection and termination with automatic resource release | Recovery by process termination |
| **IPC** | Pipe-based message, request/response and blocking-read tests | Inter-process communication |
| **Shell** | `smartsh`: one interactive interface to every feature | — |

In total there are **23 new system calls** (numbers 23–45). See
[docs/SYSCALLS.md](docs/SYSCALLS.md).

---

## How it works

### Adding a system call
Every feature follows the xv6 system call path:

```
user program ──► usys.pl stub (ecall) ──► trap.c: usertrap()
      ──► syscall.c: dispatch table ──► sysproc.c: read args
      ──► kernel implementation (proc.c, mutex.c, resource.c ...)
      ──► result copied back with either_copyout()
```

### Scheduler (`kernel/proc.c`)
- **Baseline (`sched 0`)**: the original xv6 round robin.
- **Priority (`sched 1`, default)**: runs the RUNNABLE process with the
  highest *effective* priority (0–10). The scan starts after the last
  process dispatched, so processes of equal priority take turns.
- **Aging**: a waiting process gains +1 effective priority every 10
  ticks, up to +10. Its stored priority does not change. This prevents
  starvation.
- **Statistics**: the timer interrupt advances a logical clock. Each
  process records its waiting, running and turnaround ticks, and
  system-wide totals are available through `getschedstats()`.

### Synchronization (`kernel/mutex.c`, `kernel/semaphore.c`)
Blocked processes sleep in the kernel instead of spinning. Handles carry
a generation number, so stale handles are rejected. When a process
exits, the kernel releases any mutex it still holds.

### Deadlock management (`kernel/resource.c`)
The kernel tracks **Available**, **Allocation**, **Maximum**, **Need**
and **Request** for up to 8 resource types. It has three modes:

| Mode | Behaviour |
|---|---|
| `NORMAL` | Requests block until they can be satisfied, so deadlock can occur and can be detected |
| `PREVENTION` | Requests must follow increasing resource IDs, which breaks circular wait |
| `AVOIDANCE` | Banker's algorithm: grant only if the resulting state is safe |

---

## Tech stack

| Component | Purpose |
|---|---|
| **xv6-riscv** (MIT) | Base kernel |
| **C** and a little **RISC-V assembly** | Kernel and user programs |
| **riscv64 GCC cross-compiler** | Builds RISC-V binaries on an x86 host |
| **QEMU** (`qemu-system-riscv64`) | Emulates the RISC-V machine the kernel boots on |
| **GNU Make** | Build system |
| **GDB** (`gdb-multiarch`) | Kernel debugging |
| **Ubuntu 22.04** | Development host (see [docs/environment.md](docs/environment.md)) |

---

## Build and run

Requirements (Ubuntu/Debian):

```bash
sudo apt install git build-essential gdb-multiarch qemu-system-misc \
                 gcc-riscv64-linux-gnu binutils-riscv64-linux-gnu
```

> The xv6 Makefile requires **QEMU 7.2 or newer**.

```bash
git clone https://github.com/Azlan-UI/SentinelOS.git
cd SentinelOS/xv6-riscv
make qemu            # builds the kernel and fs.img, then boots
```

At the xv6 shell prompt:

```
$ smartsh
sentinelos> help
```

Exit QEMU with **Ctrl-A**, then **X**. Run `make clean` before
rebuilding from scratch.

---

## `smartsh` commands

| Command | Description |
|---|---|
| `ps` | Process table: PID, PPID, priority, state, wait/run/turnaround ticks |
| `sched` / `stats` | Scheduler statistics and averages |
| `sched 0` / `sched 1` | Switch to the baseline or priority scheduler |
| `resources` | Resource totals and per-process Allocation / Maximum / Need / Request |
| `deadlock-check` | Run deadlock detection |
| `banker-check` | Banker's safety check and safe sequence |
| `events` | Lifecycle history of every process |
| `mutex-test`, `semaphore-test`, `ipc-test`, `event-test`, `recovery-test`, `resource-test` | Run the test programs |
| `exit` | Leave smartsh |

## Demo and test programs

All of these can also be run directly from the xv6 shell.

| Program | Demonstrates |
|---|---|
| `proccount`, `ps`, `events`, `exitest` | Process monitoring and lifecycle |
| `prioritytest`, `priorityhold`, `sched`, `schedbench`, `agingdemo` | Priorities and scheduler comparison; `agingdemo` shows aging (boot with `CPUS=1`) |
| `mutextest`, `semtest` | Mutex and semaphore semantics |
| `prodcon`, `readwrite`, `dining`, `spooler`, `banktest`, `racetest` | Classic synchronization problems |
| `resourcetest`, `deadlocktest`, `bankerunsafe` | Prevention, detection and avoidance |
| `recoverytest`, `eventtest`, `ipctest` | Recovery, termination events, IPC |

---

## Repository layout

```
SentinelOS/
├── README.md
├── docs/
│   ├── BASELINE.md          # upstream xv6 version we started from
│   ├── SYSCALLS.md          # reference for all SentinelOS system calls
│   └── environment.md       # development toolchain
└── xv6-riscv/
    ├── Makefile
    ├── PHASE4_SYNCHRONIZATION.md
    ├── kernel/
    │   ├── proc.c           # scheduler, aging, statistics, lifecycle events
    │   ├── procinfo.h       # structs shared with user space
    │   ├── mutex.c          # kernel mutexes
    │   ├── semaphore.c      # kernel semaphores
    │   ├── resource.c       # resource manager, detection, Banker's algorithm
    │   ├── resourceinfo.h
    │   ├── syscall.[ch], sysproc.c, trap.c ...
    └── user/
        ├── smartsh.c        # interactive SentinelOS shell
        └── *.c              # demos and tests
```

## Limitations

- Memory management (paging) and the file system are stock xv6.
- The deadlock manager covers resources allocated through
  `resource_*` calls. It does not cover mutexes or semaphores.
- Readers–writers uses reader preference, so writers can starve.
- Wakeup order for mutexes and semaphores is not FIFO.

## Credits

- Built on [xv6-riscv](https://github.com/mit-pdos/xv6-riscv) by
  Frans Kaashoek, Robert Morris and Russ Cox (MIT).
- SentinelOS team: [hasnat-456](https://github.com/hasnat-456),
  [Azlan-UI](https://github.com/Azlan-UI).

## License

xv6 is distributed under the MIT License. See
[xv6-riscv/LICENSE](xv6-riscv/LICENSE).
