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
