# Mini Linux Task Manager

A Qt 6 / C++17 desktop task manager for Linux and WSL2. It reads real system
and process information from procfs and presents it in a live process table.

## Implemented

- Live process table with search, numeric sorting, selection preservation, CPU,
  RSS memory, user, state, PID, and nice value.
- Background procfs monitoring in a dedicated Qt worker thread.
- CPU and RAM performance page with bounded 60-sample Qt Charts history.
- Selected-process details: PID, PPID, name, user, state, CPU, RSS, nice, and
  start-time ticks.
- End Task (SIGTERM), confirmed Force Kill (SIGKILL), and nice-value controls.
- PID/start-time identity validation and protection for PID 0, PID 1, and this
  application.
- pidfd-first signaling where the kernel provides `pidfd_open` and
  `pidfd_send_signal`.

## Build and run (Kali / Linux)

```bash
sudo apt install build-essential cmake ninja-build qt6-base-dev qt6-charts-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/LinuxMiniTaskManager
```

Run tests with:

```bash
ctest --test-dir build --output-on-failure
```

## Architecture

`SystemMonitor` runs in its own `QThread` and collects `/proc/stat`,
`/proc/meminfo`, and process snapshots through `ProcReader` and
`ProcessCollector`. Immutable snapshots are sent to the Qt GUI with queued
signals. `ProcessActionWorker` has a separate thread for process-control
requests; it calls `ProcessController` and asynchronously returns a result.

## Safety and limitations

Signal actions validate `(PID, start-time ticks)` immediately before use. On
supporting kernels pidfds bind signaling to the opened process and remove the
usual PID-reuse signal race. If unavailable, the legacy `kill(pid, signal)`
fallback necessarily retains a small check-then-kill PID-reuse race. Linux has
no pidfd equivalent for `setpriority`, so changing a nice value retains a small
check-then-setpriority PID-reuse race after validation. Permission failures are
shown to the user; the program never escalates privilege.

The other navigation pages are placeholders and are not advertised as working
features. WSL2 exposes processes inside the Linux VM, not the full native
Windows process list.
