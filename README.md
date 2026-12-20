# SentinelOS

**An Intelligent Linux-Based System Monitoring, Process Management and Resource Orchestration Platform**

SentinelOS is a menu-driven C++ toolkit for Ubuntu Linux that demonstrates core Operating System concepts: system monitoring, process management, CPU scheduling, multithreading and synchronization, inter-process communication, resource alerts, security auditing and shell automation.

> Course: Operating Systems
> Author: (your name and registration number)

---

## Modules

| # | Module | What it does | OS concepts |
|---|--------|--------------|-------------|
| 1 | System Monitor | Shows live CPU usage, RAM usage and disk space | `/proc/stat`, `/proc/meminfo`, `statvfs()` |
| 2 | Process Management | Lists processes, starts a new process, kills a process, changes priority | `/proc/PID`, `fork()`, `exec()`, `kill()`, `setpriority()` |
| 3 | CPU Scheduler | Simulates FCFS, SJF, Priority and Round Robin with Gantt chart, waiting time and turnaround time | Scheduling algorithms |
| 4 | Concurrency | Race condition vs mutex demo, producer-consumer with semaphores | Threads, mutex, semaphore |
| 5 | IPC | Shared memory and pipe (message passing) between parent and child | `shm_open()`, `mmap()`, `pipe()` |
| 6 | Resource Manager | Checks CPU/RAM/disk against user-defined limits and takes a configurable action (warn, log, run cleanup) | Resource monitoring, thresholds |
| 7 | Security and Audit | Checks file permissions, scans folders for risky files, runs basic system security checks, keeps an activity log | `stat()`, file permissions, audit log |
| 8 | Shell Automation | Bash scripts for backup, cleanup and maintenance | Bash, `tar`, `find` |

---

## Technology Stack

- **C++17** for the core functionality
- **Bash** for automation
- **Ubuntu Linux** (tested inside a VirtualBox VM)
- **Linux system calls** and the `/proc` filesystem
- **POSIX threads and semaphores** (`-pthread`)

---

## Project Structure

```
sentinelos/
  src/
    main.cpp          main menu
    scheduler.cpp     CPU scheduling algorithms
    concurrency.cpp   threads, mutex, semaphores
    ipc.cpp           shared memory and pipe
    resource.cpp      threshold alerts and actions
    security.cpp      permissions, security checks, activity log
  scripts/
    backup.sh         compressed backup of src and scripts (keeps latest 5)
    cleanup.sh        deletes old logs and old temp files
    maintenance.sh    runs backup, cleanup and a health check, writes a log
  logs/               created automatically (alerts.log, activity.log, maintenance.log)
```

---

## Requirements

```bash
sudo apt update
sudo apt install -y build-essential git
```

---

## Build and Run

```bash
git clone https://github.com/Muntaha-Adnan/sentinelos.git
cd sentinelos
g++ -pthread -o sentinelos src/*.cpp -lrt
./sentinelos
```

Always run the program from the project folder, because the `logs/` and `scripts/` folders are found relative to it.

---

## Main Menu

```
1. System Monitor
2. List Processes
3. Start Process
4. Kill Process
5. Change Priority
6. CPU Scheduler
7. Concurrency Demo
8. IPC Demo
9. Resource Manager
10. Security and Audit
0. Exit
```

---

## Usage Examples

### System Monitor (option 1)
```
CPU: 2.56 %
RAM used: 1041 MB of 1642 MB
Disk free: 16 GB of 26 GB
```

### Process Management (options 2 to 5)
1. Option 3, enter `sleep 100` to start a process and get its PID.
2. Option 2 to see it in the process list.
3. Option 5, enter the PID and a nice value such as 10.
4. Option 4, enter the PID to stop it.

### CPU Scheduler (option 6)
Enter the number of processes, then `Arrival Burst Priority` for each one, then choose the algorithm.

Example input: 3 processes: `0 5 2`, `1 3 1`, `2 1 3`, algorithm 1 (FCFS)

```
| P1 (0-5) | P2 (5-8) | P3 (8-9) |
Average Waiting Time = 3.33333
```

### Concurrency Demo (option 7)
Shows that 4 threads incrementing a shared counter without a mutex give a wrong result, while the mutex version gives exactly 400000. Then runs a producer-consumer example controlled by two semaphores.

### IPC Demo (option 8)
A child process sends a message to its parent through shared memory, and then through a pipe.

### Resource Manager (option 9)
Enter CPU, RAM and disk limits in percent, choose an action and the number of checks:
1. Warn only
2. Warn and write to `logs/alerts.log`
3. Warn, log, and run `scripts/cleanup.sh` (disk alerts only)

### Security and Audit (option 10)
1. Check the permissions of a file
2. Scan a folder for files that everyone can write to
3. System security check (root user, `/etc/shadow`, `/etc/passwd`, `/tmp` sticky bit)
4. View the activity log (`logs/activity.log`)

### Shell Automation
```bash
bash scripts/maintenance.sh
```
Creates a backup in `~/sentinelos_backups`, removes old logs and temp files, prints disk, memory and load information, and saves everything in `logs/maintenance.log`.

---

## Operating System Concepts Demonstrated

- **Process creation:** `fork()` creates a child, `exec()` replaces it with a new program.
- **Process information:** every process has a folder `/proc/PID` with its name, state and memory use.
- **Signals:** `kill()` sends `SIGTERM` to stop a process politely.
- **Scheduling:** FCFS, SJF, Priority and Round Robin, compared using waiting time and turnaround time.
- **Race condition and mutual exclusion:** a mutex lets only one thread into the critical section.
- **Synchronization:** counting semaphores control access to a bounded buffer.
- **IPC:** shared memory (fast, needs synchronization) and pipes (kernel-managed message passing).
- **Security:** file permission bits, least privilege, audit logging.

---

## Limitations

- Command-line interface only (no GUI).
- The scheduler is a simulation and does not change how the real Linux kernel schedules processes.
- Process list shows only the first 25 processes.
- Tested on Ubuntu inside VirtualBox.

---

## Future Work

- Qt graphical interface
- Preemptive scheduling algorithms (SRTF, preemptive priority)
- Message queues as a third IPC method
