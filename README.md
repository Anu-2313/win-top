# win-top (Windows System Monitor)

A simple console system monitor for Windows in C++, similar to `top`.

Features:
- CPU total usage and memory usage
- Process list with CPU% and working set (memory)
- Sorting by CPU, memory, name, PID
- Realtime refresh (default 1s)
- Kill selected process (k)

Keys:
- Arrow Up/Down: Move selection
- c/m/n/p: Sort by CPU/Mem/Name/PID; repeat to toggle ascending/descending
- k: Kill selected process (with confirmation)
- q: Quit

## Build

Requirements: CMake 3.16+, MSVC (Visual Studio) or clang-cl on Windows.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Run:
```bash
build/Release/win_top.exe
```

If you see access denied for some processes, run the terminal as Administrator.
