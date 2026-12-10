# Architecture

## Overview

Mini Linux Task Manager is a Qt 6 desktop application that monitors Linux system resources and processes through the `/proc` filesystem.

The design separates GUI presentation, monitoring, process collection, process-control operations, and Linux-specific parsing. The GUI does not read `/proc` directly or invoke Linux process-management system calls.

```text
MainWindow
 ├─ ProcessTableModel
 ├─ ProcessFilterProxy
 ├─ PerformanceWidget
 └─ Process Details view
        │
        │ queued MonitoringSnapshot signals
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

## GUI Layer

`MainWindow` owns the presentation layer.

It provides:

- Navigation between Processes, Performance, Details, and placeholder pages.
- Search and sort controls.
- The process table.
- The performance charts.
- Process details for the current selection.
- Context-menu actions for process management.
- User-visible monitoring and operation status messages.

`MainWindow` receives snapshots and action results through queued Qt signals. It does not access `/proc`, use `kill()`, or call priority-related Linux system calls directly.

## Process Table Model

`ProcessTableModel` is a `QAbstractTableModel` that exposes live `ProcessInfo` snapshots.

Columns include:

- PID
- Process name
- User
- State
- CPU percentage
- RSS memory
- Nice value

`ProcessFilterProxy` is a `QSortFilterProxyModel` used for:

- Case-insensitive filtering by process name.
- Filtering by PID.
- Numeric sorting for PID, CPU, memory, and nice value.
- Case-insensitive alphabetical sorting for process names.

The application preserves the selected process across refreshes using both PID and process start-time ticks. This prevents a newly reused PID from being treated as the previously selected process.

## Monitoring Layer

`SystemMonitor` is a `QObject` that runs in a dedicated `QThread`.

It owns a `QTimer` and performs one monitoring cycle per configured interval. The default interval is one second.

Each cycle:

1. Reads aggregate and logical CPU counters from `/proc/stat`.
2. Reads memory and swap values from `/proc/meminfo`.
3. Enumerates available numeric process directories under `/proc`.
4. Collects accessible process data.
5. Calculates system and per-process CPU usage.
6. Emits a value-based `MonitoringSnapshot` to the GUI.

Because timer events are handled serially by the worker thread’s event loop, monitoring cycles do not overlap.

## ProcReader

`ProcReader` performs low-level file access and parsing.

It reads:

- `/proc/stat`
- `/proc/meminfo`
- `/proc/<pid>/stat`
- `/proc/<pid>/status`

Parsing is separated from metric calculation. Parser methods accept text input so unit tests can use deterministic fixture data instead of depending entirely on the host system.

Malformed, missing, unreadable, or inaccessible files produce errors instead of crashes.

## System Resource Calculations

`SystemStatsCalculator` contains pure calculations and performs no file I/O.

### CPU

System CPU usage is calculated from consecutive CPU counter samples:

```text
CPU usage = (total delta - idle delta) / total delta × 100
```

Idle time includes both `idle` and `iowait`.

The aggregate CPU result is normalized to `0–100%` for the entire machine. It is not multiplied by the number of logical CPUs.

Initial samples, zero deltas, and counter resets do not produce a misleading CPU percentage.

### Memory

Linux reports memory in kilobytes. Parsed values are converted to bytes.

Used RAM is calculated as:

```text
MemTotal - MemAvailable
```

This follows Linux’s `MemAvailable` estimate, which treats reclaimable cache as available memory.

Used swap is calculated as:

```text
SwapTotal - SwapFree
```

## Process Collection

`ProcessCollector` enumerates numeric directories in `/proc`.

For each accessible process it reads:

- `/proc/<pid>/stat`
- `/proc/<pid>/status`

A process may exit between discovery and file reading. Such processes are skipped safely.

The collector obtains:

- PID
- Parent PID
- Process name
- State
- User CPU ticks
- System CPU ticks
- Total process CPU ticks
- Nice value
- Start-time ticks
- UID
- RSS memory

UID values are resolved with the re-entrant `getpwuid_r()` function and cached. If the username cannot be resolved, the numeric UID is displayed.

## Process Stat Parsing

`/proc/<pid>/stat` cannot be parsed with a simple whitespace split.

The process command name is field 2, wrapped in parentheses, and may itself contain spaces or parentheses. The parser first isolates the outer parentheses, then parses the remaining fields.

Important fields include:

- Field 3: process state
- Field 4: parent PID
- Field 14: user CPU time
- Field 15: system CPU time
- Field 19: nice value
- Field 22: process start time in ticks after boot

The combination of PID and start-time ticks identifies a process instance more safely than PID alone.

## Per-Process CPU Calculation

`ProcessCpuTracker` compares process CPU ticks across monitoring snapshots.

```text
process CPU = process tick delta / aggregate system tick delta × 100
```

The displayed value is a `0–100%` share of total machine capacity, matching the system CPU convention.

The tracker handles:

- First observations
- Processes exiting
- PID reuse
- Process counter resets
- System counter resets
- Zero sampling intervals

## Performance Page

`PerformanceWidget` displays real system data from `MonitoringSnapshot`.

It provides:

- Current CPU percentage
- Used and total RAM
- Available RAM percentage
- CPU history graph
- RAM history graph

History is bounded to 60 samples, preventing unbounded memory growth.

## Process Details

The Details page reflects the current table selection and displays:

- Process name
- PID
- Parent PID
- User
- State
- CPU percentage
- RSS memory
- Nice value
- Start-time ticks

If the process disappears or is replaced by PID reuse, the application does not associate the new process with the old selection.

## Process Action Worker

`ProcessActionWorker` runs in a separate `QThread`.

The GUI sends queued requests for:

- SIGTERM termination
- SIGKILL force termination
- Nice-value changes

The worker calls `ProcessController` and sends a queued result back to `MainWindow`.

This keeps process-control operations, procfs revalidation, and possible NSS lookup delays outside the GUI thread.

## ProcessController Safety

`ProcessController` handles Linux process-management operations.

Before every action it:

1. Rejects PID `0`.
2. Rejects PID `1`.
3. Rejects the Task Manager process itself.
4. Re-reads `/proc/<pid>/stat`.
5. Confirms the current start-time ticks match the selected process.
6. Rejects exited, stale, or PID-reused processes.

### Signaling

For End Task and Force Kill, the controller prefers:

- `pidfd_open(2)`
- `pidfd_send_signal(2)`

A pidfd refers to a specific process instance. When pidfd support is available, it avoids signaling a reused PID after the descriptor is opened.

End Task sends `SIGTERM`.

Force Kill sends `SIGKILL` only after the GUI asks for explicit user confirmation.

### Fallback behavior

Some Linux kernels do not support pidfd system calls. In that case, the controller falls back to:

```cpp
kill(pid, signal)
```

The fallback validates PID and start-time ticks before signaling, but it cannot remove the small race between validation and `kill()`. It must not be considered completely PID-reuse-safe.

### Nice values

Priority changes use:

- `getpriority(2)`
- `setpriority(2)`

Supported nice values range from `-20` to `19`.

Linux does not provide a pidfd-based priority API. Therefore, nice-value operations retain a small check-then-setpriority PID identity race after validation.

Permission failures are returned to the GUI. The application never attempts to elevate privileges.

## Thread Lifecycle

The application uses two independent worker threads:

- Monitoring thread: owns `SystemMonitor`.
- Action thread: owns `ProcessActionWorker`.

On application shutdown:

1. Monitoring is stopped through a blocking queued call.
2. The monitoring thread is asked to quit.
3. The action thread is asked to quit.
4. Both threads are joined before application exit.

The worker objects are deleted when their corresponding threads finish.

## Known Limitations

- WSL2 exposes Linux VM processes, not the complete Windows process list.
- pidfd signaling depends on kernel support.
- The legacy `kill()` fallback retains a narrow PID-reuse race.
- Nice-value operations retain a narrow PID-reuse race.
- More favorable priorities may require additional permission.
- Disk, network, GPU, services, startup apps, process trees, and thread monitoring are not implemented.
- Placeholder navigation pages are intentionally not functional.
