# System statistics (Milestone 2)

`ProcReader` is responsible solely for safely reading and parsing procfs text.
Its parsing methods accept strings so unit tests can use fixed fixtures instead
of depending on host state. It requires all requested `/proc/meminfo` fields
and the first eight aggregate CPU counters. Values from `meminfo` are reported
by Linux in kB and are converted to bytes immediately.

`SystemStatsCalculator` contains no file I/O. CPU utilization compares two
counter snapshots using `(total delta - idle delta) / total delta * 100`, where
idle includes both `idle` and `iowait`. It returns no value for the initial
sample, a zero total delta, or a counter reset. The aggregate percentage is
normalized to **0–100% across all logical CPUs**; it is not multiplied by the
number of cores. Individual logical-CPU counters are retained in the snapshot
for a later monitoring layer.

Used RAM is `MemTotal - MemAvailable`; this deliberately counts reclaimable
cache as available, following Linux's `MemAvailable` estimate. Swap usage is
`SwapTotal - SwapFree`. Division by zero and impossible values such as free
memory above the total are safely reported as zero usage.

# Process monitoring (Milestone 3)

`ProcessCollector` enumerates numeric `/proc` entries and skips any process
whose `stat` or `status` file cannot be read or parsed. This is intentional:
processes may exit, or permissions may change, between enumeration and file
access. UID-to-name lookups use `getpwuid_r` and are cached for a collection
instance; an unresolved UID is displayed as its numeric value.

`/proc/[pid]/stat` cannot be split on whitespace because field 2 (`comm`) is
wrapped in parentheses and may itself contain spaces or parentheses. The parser
first isolates the outer parentheses, then reads the remaining fields. It uses
state (3), user/system CPU ticks (14/15), nice value (19), and process start
time in ticks after boot (22). Start time pairs with PID to prevent samples for
a newly reused PID from being compared with the old process.

`VmRSS` from `/proc/[pid]/status` is resident physical memory in kB, converted
to bytes. It excludes swapped-out pages and is not the process's total virtual
address space. Process CPU is `process tick delta / aggregate system tick
delta * 100`, so it is a 0–100% share of total machine capacity, consistent
with the system CPU convention. Initial, zero-delta, reset, and PID-reuse
samples report 0% until a valid next interval exists.

# Background monitoring (Milestone 4)

`SystemMonitor` is a `QObject` moved to a dedicated `QThread` by its owner.
It creates its `QTimer` only after entering that thread, reads procfs and
enumerates processes there, and emits value-only `MonitoringSnapshot` objects
through queued signals. A timer timeout cannot overlap another collection
because Qt delivers it serially on the worker event loop. `stop()` stops the
timer before emitting `stopped`; the owner then quits and joins the thread.

# Process actions and safety

`ProcessActionWorker` runs separately from both the GUI and `SystemMonitor`.
The GUI emits queued action requests and receives queued completion results, so
procfs revalidation, NSS lookup, and Linux process-control calls do not block
the interface. `ProcessController` rejects PID 0, PID 1, and its own PID, then
re-reads `/proc/[pid]/stat` and matches start-time ticks before every action.

For SIGTERM and SIGKILL it attempts `pidfd_open(2)` followed by
`pidfd_send_signal(2)`. A pidfd binds the signal to that process instance and
avoids PID reuse after the descriptor is opened. Kernels without these syscalls
fall back to `kill(2)` after validation; this fallback retains an unavoidable
check-then-kill race and must not be described as PID-reuse-proof. Linux offers
no pidfd form of `getpriority(2)` or `setpriority(2)`, so nice-value operations
also retain a small check-then-setpriority PID identity race.
