<div align="center">

<h1>Compiler Register Allocation Algorithms</h1>
<p>C++17 CLI tool for compiler register allocation via interference-graph coloring,<br>
with spilling, splitting, and free-choice strategies.</p>

[![C++17][cpp-badge]][cpp-url]
[![CMake][cmake-badge]][cmake-url]
[![MIT License][license-badge]][license-url]
[![GitHub Stars][stars-badge]][stars-url]

<!-- TODO: add images/logo.png -->
<!-- TODO: add images/screenshot.png -->

</div>

---

## About The Project

This tool simulates the **register-allocation** phase of an optimising compiler. It reads
live-range and configuration files, constructs **webs** from those live ranges, builds an
**interference graph**, and runs one of four allocation algorithms selected by the config file:

| Algorithm | Config key | Description |
|-----------|-----------|-------------|
| **Basic graph coloring** (T2.1) | `BASIC` | Greedy coloring — no spill or split |
| **Spilling** (T2.2) | `SPILLING` | Iteratively spills high-degree webs to memory |
| **Web splitting** (T2.3) | `SPLITTING` | Splits live ranges at hotspots to reduce graph degree |
| **Free** (T2.4) | `FREE` | Free-choice strategy combining spilling and splitting |

Results are written to `allocation.txt` (or a custom output path). Infeasible allocations —
where more webs exist than available registers — are reported with a warning rather than
crashing. Doxygen-generated HTML documentation is available via the included `Doxyfile`.

---

## Built With

[![C++17][cpp-badge]][cpp-url] [![CMake][cmake-badge]][cmake-url]

---

## Getting Started

### Prerequisites

| Tool | Minimum version |
|------|----------------|
| CMake | ≥ 3.10 |
| C++ compiler | C++17-capable — GCC (MinGW/MSYS2) on Windows; `g++` on Linux/macOS |

### Build

**Windows (PowerShell + MinGW):**
```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
```

**Linux / macOS / WSL:**
```bash
# Use a separate build directory if sharing the repo with a Windows host
cmake -S . -B build-linux
cmake --build build-linux
```

**Rebuild after changes (no reconfigure needed):**
```powershell
cmake --build build        # Windows
cmake --build build-linux  # Linux/macOS
```

**Clean rebuild:**
```powershell
Remove-Item -Recurse -Force build   # Windows PowerShell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
```

---

## Usage

### Interactive mode

```powershell
.\build\main.exe          # Windows
./build-linux/main        # Linux/macOS
```

Presents a menu to load live-range and configuration files, then choose which algorithm to run.

### Batch mode (`-b`)

```
main -b <ranges.txt> <registers.txt> [output.txt]
```

Example using the bundled test files:

```powershell
.\build\main.exe -b tests\ranges\ranges1.txt tests\registers\registers1.txt
```

Output is written to `allocation.txt` (default) or the path given as the optional 4th argument.
Diagnostic messages (loaded live ranges, webs constructed, registers available) are sent to
`stderr` so they don't pollute the output file.

---

## License

Distributed under the MIT License. See [`LICENSE`](LICENSE) for details.

---

## Contact

GitHub: [@RiquiFeup](https://github.com/RiquiFeup)

<!-- Badge definitions -->
[cpp-badge]: https://img.shields.io/badge/C%2B%2B-17-blue?logo=cplusplus&logoColor=white
[cpp-url]: https://en.cppreference.com/w/cpp/17
[cmake-badge]: https://img.shields.io/badge/CMake-3.10%2B-064F8C?logo=cmake&logoColor=white
[cmake-url]: https://cmake.org/
[license-badge]: https://img.shields.io/badge/License-MIT-yellow.svg
[license-url]: LICENSE
[stars-badge]: https://img.shields.io/github/stars/RiquiFeup/Compiler-Register-Allocation-Algorithms?style=social
[stars-url]: https://github.com/RiquiFeup/Compiler-Register-Allocation-Algorithms/stargazers
