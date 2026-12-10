# Mini Linux Task Manager

A lightweight Linux desktop task manager built with C++17, Qt 6 Widgets, CMake, and the Linux `/proc` filesystem.

The application monitors real Linux processes and system resources, provides a searchable and sortable process table, displays CPU and memory history, and supports safe basic process-management operations.

## Objectives

This project demonstrates practical Linux operating-system concepts:

- Process discovery through `/proc`
- CPU and memory accounting
- Process states, scheduling priority, and nice values
- Linux signals and process termination
- PID reuse and process identity validation
- Qt Model/View programming
- Qt multithreading with worker objects and queued signals
- Safe GUI updates from background monitoring data

## Technologies

- C++17
- Qt 6 Widgets
- Qt 6 Charts
- CMake
- Ninja
- GCC / G++
- Linux `/proc`
- Linux system calls
- Kali Linux under WSL2

## Implemented Features

### Process monitoring

- Enumerates accessible Linux processes from numeric `/proc/<pid>` directories.
- Displays:
  - PID
  - Process name
  - User
  - State
  - CPU usage
  - RSS memory usage
  - Nice value
- Safely handles processes that exit during collection.
- Handles inaccessible and malformed `/proc` entries without crashing.
- Parses `/proc/<pid>/stat` correctly when process names contain spaces or parentheses.
- Uses process start-time ticks with PID values to distinguish PID reuse.

### Process table

- Live process table using `QAbstractTableModel`.
- Case-insensitive filtering by process name or PID.
- Numeric sorting for PID, CPU percentage, memory usage, and nice value.
- Search box and table-header sorting.
- Preserves selected process identity across refreshes when the PID and start time still match.
- Preserves table scroll position across monitoring updates.

### System performance

- Reads aggregate CPU counters from `/proc/stat`.
- Reads RAM and swap information from `/proc/meminfo`.
- Calculates CPU utilization using differences between snapshots.
- Uses `MemAvailable` to estimate available and used memory.
- Displays live CPU and RAM history using Qt Charts.
- Limits graph history to 60 samples to prevent unbounded memory growth.

### Process details

The Details page shows information for the currently selected process:

- Process name
- PID
- Parent PID
- User
- State
- CPU usage
- Resident memory usage
- Nice value
- Start-time ticks

If the selected process disappears during monitoring, its previous identity is not reused for another process with the same PID.

### Process management

The process-table context menu provides:

- **End Task** — sends `SIGTERM`
- **Force Kill** — sends `SIGKILL` after an explicit confirmation dialog
- **Priority presets**
  - High: `-10`
  - Normal: `0`
  - Low: `10`
- **Custom priority** — accepts a nice value from `-20` through `19`

Protected targets cannot be modified:

- PID `0`
- PID `1`
- The Task Manager process itself

## Architecture

```text
MainWindow
 ├─ ProcessTableModel
 ├─ ProcessFilterProxy
 ├─ PerformanceWidget
 └─ Details page
        │
        │ queued snapshots
        ▼
SystemMonitor worker thread
 ├─ ProcReader
 ├─ SystemStatsCalculator
 ├─ ProcessCollector
 └─ ProcessCpuTracker
        │
        ▼
Linux /proc filesystem

MainWindow
        │
        │ queued process-action requests
        ▼
ProcessActionWorker thread
        │
        ▼
ProcessController
 ├─ pidfd_open / pidfd_send_signal
 ├─ kill fallback
 ├─ getpriority
 └─ setpriority
```

### Monitoring thread

`SystemMonitor` runs in a dedicated `QThread`.

It periodically:

1. Reads CPU counters from `/proc/stat`.
2. Reads RAM and swap counters from `/proc/meminfo`.
3. Enumerates process directories in `/proc`.
4. Parses accessible process information.
5. Calculates system and per-process CPU usage.
6. Sends a complete monitoring snapshot to the GUI using queued Qt signals.

The worker never accesses or modifies Qt widgets.

### Process action thread

`ProcessActionWorker` runs independently from the monitoring thread.

The GUI sends queued requests for termination or priority changes. The worker calls `ProcessController`, then sends a result back to the GUI through a queued signal. This keeps potentially blocking process-control operations out of the GUI thread.

## Linux `/proc` Data

### System CPU

The application reads the aggregate `cpu` line from `/proc/stat`:

- `user`
- `nice`
- `system`
- `idle`
- `iowait`
- `irq`
- `softirq`
- `steal`

CPU utilization is calculated from changes between two samples:

```text
CPU usage = (total delta - idle delta) / total delta × 100
```

The displayed aggregate CPU percentage is normalized to `0–100%` for the entire machine.

### Memory

The application reads these fields from `/proc/meminfo`:

- `MemTotal`
- `MemAvailable`
- `MemFree`
- `Buffers`
- `Cached`
- `SwapTotal`
- `SwapFree`

Linux reports memory values in kilobytes; the application converts them to bytes.

Used RAM is calculated as:

```text
used RAM = MemTotal - MemAvailable
```

Used swap is calculated as:

```text
used swap = SwapTotal - SwapFree
```

### Process information

The application reads:

- `/proc/<pid>/stat`
- `/proc/<pid>/status`

Important process fields include:

- State: field 3 in `stat`
- Parent PID: field 4 in `stat`
- User CPU ticks: field 14 in `stat`
- System CPU ticks: field 15 in `stat`
- Nice value: field 19 in `stat`
- Process start time: field 22 in `stat`
- UID: `Uid` in `status`
- Resident memory: `VmRSS` in `status`

`VmRSS` represents resident physical memory. It is not total virtual memory and does not include swapped-out memory.

## Process Safety

Before every process-management operation, the application:

1. Rejects PID `0`, PID `1`, and its own PID.
2. Re-reads `/proc/<pid>/stat`.
3. Verifies that the current start-time ticks match the selected process.
4. Rejects the operation if the process has exited or the PID has been reused.

### pidfd signaling

When supported by the Linux kernel, the application uses:

- `pidfd_open()`
- `pidfd_send_signal()`

A pidfd binds the signal operation to a specific process instance, avoiding the usual PID-reuse race after the descriptor is opened.

### Legacy fallback limitation

If pidfd system calls are not available, the application falls back to:

```cpp
kill(pid, signal)
```

The fallback validates PID and start time before signaling, but it still has a small unavoidable check-then-kill race if a PID is reused between validation and `kill()`.

### Nice-value limitation

Linux does not provide a pidfd-based version of:

- `getpriority()`
- `setpriority()`

Therefore, nice-value updates also retain a small check-then-setpriority PID identity race after validation.

The application never attempts to elevate privileges. Permission failures are returned to the user.

## Build Requirements

Install the required packages on Kali Linux or another Debian-based Linux distribution:

```bash
sudo apt update
sudo apt install -y \
  build-essential \
  cmake \
  ninja-build \
  qt6-base-dev \
  qt6-base-dev-tools \
  qt6-charts-dev
```

## Build

From the project directory:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

## Run

The executable is named:

```bash
./build/LinuxMiniTaskManager
```

Do not use `./build/task_manager`; that file does not exist.

Under WSL2, GUI execution requires WSLg or another configured Linux display server.

## Tests

Run the complete test suite:

```bash
ctest --test-dir build --output-on-failure
```

Current test coverage includes:

- Domain model defaults
- CPU counter parsing and calculations
- Memory parsing and calculations
- Process stat/status parsing
- Process names containing spaces and parentheses
- PID reuse handling
- Process CPU tracking
- Live `/proc` collection sanity checks
- Monitoring worker startup and shutdown
- Process table filtering and numeric sorting
- Protected and invalid process-controller targets

Tests avoid signaling unrelated system processes.

## Demonstration Guide

For an OS Lab demonstration:

1. Build and launch the application.
2. Open the **Processes** page.
3. Search by a process name or PID.
4. Sort by CPU, Memory, PID, or Nice value.
5. Select a process and open the **Details** page.
6. Open the **Performance** page to show live CPU and RAM graphs.
7. Right-click a safe user-owned test process to demonstrate:
   - End Task
   - Force Kill confirmation
   - Nice-value controls
8. Explain that PID/start-time validation and pidfds are used to reduce PID-reuse risks.

Use only disposable test processes for process-management demonstrations.

## Known Limitations

- WSL2 reports Linux VM processes, not all native Windows processes.
- pidfd signaling depends on kernel support.
- The legacy `kill()` fallback has a narrow PID-reuse race.
- Nice-value changes have a narrow PID-reuse race because Linux has no pidfd priority API.
- Changing to a more favorable nice value may require elevated permission.
- Disk, network, GPU, startup-app, service, and process-tree monitoring are not implemented.
- Several navigation pages remain placeholders and are not functional.

## License

This project is intended for educational and operating-systems laboratory use.
