# 100 Battles: Build and Dependency Guide

## Purpose

This document describes how to configure, build, test, and launch **100 Battles** from source. It aims to make the CMake workflow reproducible without relying on machine-specific Visual Studio project settings.

> **Status:** Windows/MSVC gameplay and the 60-case Catch2 suite have been verified during development. The commands below are a recommended portable baseline; executable locations, Docker behavior, and clean-machine setup should be checked against the current repository before labeling them fully verified.

## Project and toolchain

- **Language:** C++20
- **Build system:** CMake 3.16+
- **Application target:** `game_main`
- **Test target:** `tests`
- **Libraries:** SDL2, OpenGL, Dear ImGui, embedded SQLite, Catch2 v3.5.0
- **Primary development environment:** Windows 11, Visual Studio 2022/MSVC, vcpkg

## Repository layout

```text
100_Battles/
├── CMakeLists.txt
├── main.cpp
├── include/
│   └── ui/
├── src/
│   ├── sqlite3.c
│   └── ui/
├── tests/
├── external/
│   ├── imgui/
│   └── SDL2/
├── data/
│   └── game.db
├── README.md
├── ARCHITECTURE.md
├── TESTING.md
└── BUILD.md
```

Additional CSV source data and dependency files may be present. The application code reviewed so far directly requires `data/game.db` at runtime; CSV files have not been established as direct runtime dependencies.

## Dependencies

| Dependency | Provisioning | Role |
|---|---|---|
| SDL2 | vcpkg for the documented Windows setup | Windowing and input |
| OpenGL | `find_package(OpenGL REQUIRED)` | Rendering |
| Dear ImGui | Vendored under `external/imgui` and built by CMake | UI |
| SQLite | Compiled from `src/sqlite3.c` | Game data |
| Catch2 v3.5.0 | CMake `FetchContent` | Automated tests |

The current CMake setup finds SDL2 with `find_package(SDL2 CONFIG REQUIRED)` and downloads Catch2 from its Git repository when necessary. Initial configuration may require network access.

## Windows setup (Visual Studio 2022 + vcpkg)

### Prerequisites

1. Install Visual Studio 2022 with the **Desktop development with C++** workload.
2. Install CMake and Git, if not already available.
3. Install or clone vcpkg and bootstrap it according to its instructions.
4. Use a terminal with the appropriate MSVC toolchain available, such as a Visual Studio Developer PowerShell.

Set `VCPKG_ROOT` to your own vcpkg location:

```powershell
$env:VCPKG_ROOT = 'C:\path\to\vcpkg'
```

Install SDL2 for the chosen triplet:

```powershell
& "$env:VCPKG_ROOT\vcpkg.exe" install sdl2:x64-windows
& "$env:VCPKG_ROOT\vcpkg.exe" list
```

The example uses `x64-windows`. Match the triplet to the architecture of your compiler and build.

### Configure

From the repository root:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
```

If `build/` was previously configured with a different generator or toolchain, use a fresh build directory instead of reusing incompatible cached settings.

### Build

```powershell
cmake --build build --config Debug
```

Build only a selected target when needed:

```powershell
cmake --build build --config Debug --target game_main
cmake --build build --config Debug --target tests
```

For a release build:

```powershell
cmake --build build --config Release
```

## Run the game

**Run from the repository root.** `GameInitializer` resolves the SQLite database using the relative path `data/game.db`.

With a Visual Studio multi-configuration generator, the executable is commonly located at:

```powershell
.\build\Debug\game_main.exe
```

For Release, use the corresponding `Release` directory. Other generators may place executables elsewhere. The current working directory must still contain `data/game.db` at the expected relative path.

If the game reports that the database is missing, first verify your terminal's working directory and the file's location rather than copying databases into arbitrary build folders.

## Run automated tests

CTest is the preferred build-system entry point:

```powershell
ctest --test-dir build -C Debug --output-on-failure
```

Alternatively, run the Catch2 executable directly when its location is known:

```powershell
.\build\Debug\tests.exe
```

The most recently confirmed baseline was **60 passing Catch2 test cases** with gameplay manually verified. Test discovery, working directories, and output locations should be verified on a fresh build. See `TESTING.md` for test scope and regression coverage.

## Runtime data and working directories

Required for normal startup:

```text
data/game.db
```

The program checks that this database file exists before opening it. SQLite tables and item/enemy records are then loaded by `DatabaseManager`.

In-memory SQLite databases are used by integration tests to isolate malformed schemas and records from the production database.

For Visual Studio launch configurations, ensure the debugger's **working directory** is the repository root. A successful compile does not guarantee correct runtime asset resolution.

## Other build environments

The previous development notes recorded these environments:

| Environment | Recorded outcome | Qualification |
|---|---|---|
| Windows 11 + MSVC + vcpkg | Build and GUI gameplay verified | Primary development workflow |
| macOS GitHub Actions | Build reported successful | Workflow and current configuration still need re-verification |
| Ubuntu 22.04 ARM64 / Raspberry Pi | Build reported successful | GUI execution was not verified from an SSH-only session |

These reports should not be interpreted as a promise that the Windows vcpkg commands work unchanged on macOS or Linux. Each platform needs its own SDL2/OpenGL dependency configuration and a compatible toolchain.

### Headless Linux limitation

An SSH-only Raspberry Pi session previously produced:

```text
SDL_Init failed: No available video device
```

This indicates that the attempted GUI run did not have an available video environment. It does **not** mean the source failed to compile. Test or run the graphical application in a properly configured desktop/display environment.

## Docker (pending configuration verification)

Earlier project notes listed Docker Desktop with WSL2 on Windows and these commands:

```powershell
docker compose up
docker build -t 100-battles .
```

**Do not treat these as verified instructions until the repository's `Dockerfile` and Compose configuration have been inspected.** In particular, document whether the container builds the application, runs tests, or supports graphical execution. Containerized compilation and SDL/OpenGL GUI execution are separate concerns.

## SDL entry-point notes

Earlier Windows troubleshooting involved `SDL_MAIN_HANDLED` and linker messages mentioning `main` or `SDL_main`.

Whether the macro is required depends on the current `main.cpp`, SDL setup, and linked entry-point libraries. Verify the active configuration before adding or removing the macro; it should not be presented as a universal requirement.

## Troubleshooting

### CMake cannot find SDL2

- Confirm `VCPKG_ROOT` points to the intended vcpkg installation.
- Confirm SDL2 is installed for the selected triplet.
- Confirm the vcpkg toolchain file was passed **during initial configuration**.
- Reconfigure in a fresh build directory if the cached toolchain is wrong.

### Application starts but cannot load the database

- Confirm `data/game.db` exists.
- Confirm the process working directory is the repository root.
- Check the first database error message before changing schema or file paths.

### Executable not found at `build/Debug`

- Check which CMake generator was used.
- Check whether Debug or Release was built.
- Inspect the actual output path for the `game_main` or `tests` target.

### Tests fail only after changing headers or CMake

- Read the **first compiler diagnostic**, not just the final failed build target.
- Check for missing direct includes after removing transitive dependencies.
- Reconfigure and rebuild the affected targets.

### SDL reports no video device

- Verify that a graphical display session or compatible display backend is available.
- Distinguish successful compilation from successful GUI launch.

## Clean-build verification checklist

Before describing a platform as supported:

- [ ] Configure from a clean build directory.
- [ ] Build `game_main` and `tests` successfully.
- [ ] Run the complete Catch2/CTest suite.
- [ ] Launch the game from the documented working directory.
- [ ] Verify character selection, combat, store, and database loading.
- [ ] Record the OS, compiler, generator, architecture, and dependency versions.
- [ ] Verify Docker/CI claims against the actual configuration files.

## Related documents

- `README.md`: Project overview and features.
- `ARCHITECTURE.md`: Systems, state flow, and ownership.
- `TESTING.md`: Test strategy and regression coverage.

This guide describes the current CMake-based workflow while keeping unverified portability and container claims explicit.
