# Building OpenVR Advanced Settings

OpenVR Advanced Settings (OVRAS) is a C++20 / Qt 6 application built with CMake.

* [Requirements](#requirements)
  * [All platforms](#all-platforms)
  * [Windows](#windows-requirements)
  * [Linux](#linux-requirements)
* [Reference toolchain](#reference-toolchain)
* [Getting the source](#getting-the-source)
* [Building on Windows](#building-on-windows)
* [Building on Linux](#building-on-linux)
  * [Cross-compiling for arm64](#cross-compiling-for-arm64)
* [Build options](#build-options)
* [Build output](#build-output)
* [Translations](#translations)
* [Code formatting](#code-formatting)
* [Troubleshooting](#troubleshooting)

## Requirements

### All platforms

| Requirement | Minimum | Notes |
|---|---|---|
| CMake | **4.1** | Enforced by `CMakeLists.txt` and `CMakePresets.json`. |
| Ninja | any recent | Every preset uses the Ninja generator. |
| C++ compiler | **C++20** | MSVC on Windows; Clang or GCC on Linux. |
| Qt | **6.8** | Enforced by `qt_standard_project_setup(REQUIRES 6.8)`. |
| Vulkan | headers + loader | Found with `find_package(Vulkan REQUIRED)`. |
| clang-format | **20** (23 recommended) | Contributors only, not needed to build. See [Code formatting](#code-formatting). |

Qt modules you need:

- Qt Base (Gui, Widgets, and the private Gui headers used for QRhi)
- Qt Declarative (Qml, Quick, Quick Controls 2)
- Qt Multimedia
- Qt WebSockets
- Qt SVG
- Qt Linguist tools (for translations)
- Qt DBus (Linux only, for media keys; part of Qt Base on Linux)

### Windows requirements

- **Visual Studio** with *Desktop development with C++*.
- **Qt 6.8+, MSVC 64-bit kit**
- **Vulkan SDK** from [LunarG](https://vulkan.lunarg.com/sdk/home#windows).
  The installer sets `VULKAN_SDK`, which CMake uses to find it.

The app links against `ole32` and `user32` from the Windows SDK. The MSVC
runtime DLLs get copied next to the executable when you install. The UCRT is
assumed to be present, as it is on Windows 10 and later.

### Linux requirements

- **Clang** (the `linux-clang-*` presets, recommended) **or GCC** (the `linux-*`
  presets), with C++20 support
- **lld**, if you use Clang
- **Qt 6.8+**. Most distribution repositories ship older Qt (Ubuntu 24.04 has
  6.4), so you'll usually need the
  [Qt online installer](https://www.qt.io/download-qt-installer-oss) and the
  *Desktop gcc 64-bit* kit (`gcc_64`).
- **Vulkan** headers and loader
- **OpenGL** development headers, which Qt Gui needs
- **pkg-config**
- **X11**, **Xt** and **Xtst**, for sending keyboard input. Optional: see `noX11`.
- **PipeWire** (`libpipewire-0.3`), for the Audio tab. The build falls back to
  **PulseAudio** (`libpulse`) if PipeWire isn't found. Optional: see `noPulse`
  and `usePulse`.

On Debian or Ubuntu:

```bash
sudo apt install build-essential clang lld ninja-build pkg-config git \
    libgl1-mesa-dev libvulkan-dev libx11-dev libxt-dev libxtst-dev \
    libpipewire-0.3-dev libxkbcommon-dev libxcb-cursor0
```

`libxcb-cursor0` is needed to run the Qt online installer and Qt apps under X11.

Ubuntu 24.04 ships CMake 3.28, which is too old. Install a newer one, for
example with pipx:

```bash
sudo apt install pipx
pipx install cmake
```

## Reference toolchain

These are what the project is currently built with. Specific attention should be mentioned with QT versions, as we do use some things that may be changed on non-major version changes, and unfortunatly things like QRHI require this.

| | Windows x64 | Linux x64 | Linux arm64 (cross) |
|---|---|---|---|
| OS | Windows 11 | Ubuntu 24.04 | Ubuntu 24.04 host, aarch64 target |
| Compiler | MSVC 19.51 (Visual Studio 2026, toolset 14.51) | Clang 18.1.3 + lld | Clang 18.1.3 + lld, `--target=aarch64-linux-gnu` |
| CMake | 4.3.1 (bundled with VS) | 4.4.4 (pipx) | 4.4.4 (pipx) |
| Generator | Ninja | Ninja | Ninja |
| Qt | 6.12.0 `msvc2022_64` | 6.12.0 `gcc_64` | 6.12.0 `gcc_arm64` (host tools from `gcc_64`) |
| Vulkan | Vulkan SDK 1.4.321.1 | distro `libvulkan-dev` | distro `libvulkan-dev:arm64` |
| Audio backend | Windows Core Audio | PipeWire 1.0.5 | PipeWire 1.0.5 |
| Preset | `x64-Release` | `linux-clang-Release` | `linux-arm64-clang-Release` |
| clang-format | 23.1.4 (LLVM installer) | — | — |

## Building on Windows

1. **Open a shell with the MSVC environment loaded.** Use the *x64 Native
   Tools Command Prompt* or *Developer PowerShell for VS*, or run `vcvars64.bat`
   yourself:

   ```bat
   "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
   ```

   The presets use Ninja with an *external* toolset, so CMake relies on this
   environment to find `cl.exe` and the SDK headers. Without it, the build
   fails with missing standard headers.

2. **Tell CMake where Qt is.** Set `Qt6_DIR` to the Qt kit's CMake directory:

   ```bat
   set Qt6_DIR=C:\Qt\6.12.0\msvc2022_64\lib\cmake\Qt6
   ```

   Setting `CMAKE_PREFIX_PATH=C:\Qt\6.12.0\msvc2022_64` works too. You can also
   put either variable in a `CMakeUserPresets.json`

3. **Configure and build:**

   ```bat
   cmake --preset x64-Release
   cmake --build --preset x64-Release
   ```

## Building on Linux

1. **set cmake prefix path**, if it isn't installed system-wide:

   ```bash
   export CMAKE_PREFIX_PATH=$HOME/Qt/6.12.0/gcc_64
   ```

2. **Configure and build:**

   ```bash
   cmake --preset linux-clang-Release
   cmake --build --preset linux-clang-Release
   ```

   Available presets:

   | Preset | Compiler |
   |---|---|
   | `linux-clang-Debug` / `-RelWithDebInfo` / `-Release` | Clang + lld (recommended) |
   | `linux-Debug` / `-RelWithDebInfo` / `-Release` | System default (usually GCC) |

### Cross-compiling for arm64 (for Frame)

Builds for `__linux__` + `__aarch64__` set `k_nativeHeadsetBuild`

The arm64 presets cross-compile from an x64 Debian/Ubuntu host using
multiarch. You need:

- Two Qt kits: the x64 host kit (`gcc_64`), which supplies `moc`, `rcc` and
  the QML tools, and the arm64 target kit (`gcc_arm64`)
- The arm64 sysroot: `g++-aarch64-linux-gnu`, which also provides libc and
  libstdc++ for the Clang preset
- arm64 versions of the development libraries

Steps:

1. Enable arm64 packages. On Ubuntu this also means adding `ports.ubuntu.com`
   sources for `arm64`.

   ```bash
   sudo dpkg --add-architecture arm64
   sudo apt update
   sudo apt install g++-aarch64-linux-gnu lld \
       libgl1-mesa-dev:arm64 libvulkan-dev:arm64 libx11-dev:arm64 \
       libxt-dev:arm64 libxtst-dev:arm64 libpipewire-0.3-dev:arm64 libxkbcommon-dev:arm64
   ```

2. Point the presets at both Qt kits:

   ```bash
   export QT_HOST_PATH=$HOME/Qt/6.12.0/gcc_64
   export QT_ARM64_DIR=$HOME/Qt/6.12.0/gcc_arm64
   ```

3. Configure and build:

   ```bash
   cmake --preset linux-arm64-clang-Release
   cmake --build --preset linux-arm64-clang-Release
   ```

   | Preset | Compiler |
   |---|---|
   | `linux-arm64-clang-Release` | Clang + lld targeting `aarch64-linux-gnu` (recommended) |
   | `linux-arm64-Debug` / `-RelWithDebInfo` / `-Release` | `aarch64-linux-gnu-g++` |

## Build options

Pass these at configure time, for example
`cmake --preset linux-clang-Release -DnoX11=ON`.

| Option | Platform | Effect |
|---|---|---|
| `OVRAS_VERSION=x.y.z` | all | Overrides the application version (default set in `CMakeLists.txt`). |
| `warnings_as_errors=ON` | all | Treats compiler warnings as errors (`/WX` or `-Werror`). |
| `debugSymbolsAndLogs=ON` | all | Defines `ENABLE_DEBUG_LOGGING` for extra logging. |
| `noX11=ON` | Linux | Builds without X11/Xtst. Keyboard input becomes a no-op. |
| `noDBUS=ON` | Linux | Builds without Qt DBus. Media keys become a no-op. |
| `usePulse=ON` | Linux | Uses PulseAudio even when PipeWire is available. |
| `noPulse=ON` | Linux | Builds without an audio backend. Audio device control is disabled. |

## Build output

Paths are relative to `out/build/<preset>/`.

| Platform | Location | Contents |
|---|---|---|
| Windows | `<Config>/` (e.g. `Release/`) | `AdvancedSettings.exe`, deployed Qt runtime, `openvr_api.dll`, manifests, fonts. Ready to run. |
| Linux | `<Config>/` | Executable and support files. Uses the Qt in your build environment. |
| Linux | `deploy/<Config>/` | Self-contained package: `bin/`, `lib/` (Qt and `libopenvr_api.so`, found through `$ORIGIN/../lib`), plugins, QML, licenses. Symlinks are replaced with real files. |

## Translations

Translation sources are the `.ts` files in [`translations/`](../translations/).
The list of languages is `I18N_TRANSLATED_LANGUAGES` in `CMakeLists.txt`, and
it must match `languageModel` in `src/res/qml/common/mainwidget.qml`.

When you add or change user-facing strings, refresh the `.ts` files with:

```bash
cmake --build --preset <preset> --target update_translations
```

The compiled `.qm` files are generated during the normal build and embedded
under `:/i18n`.

## Code formatting

All `*.cpp` and `*.h` files under `src/` are formatted with `clang-format`,
using the `.clang-format` file in the repository root. The config needs
clang-format **23**

Installing it:

- **Windows:** the [LLVM installer](https://github.com/llvm/llvm-project/releases)
  puts `clang-format.exe` in `C:\Program Files\LLVM\bin`.
- **Linux:** distribution packages are often too old.
  Use `pipx install clang-format`, or the packages from
  [apt.llvm.org](https://apt.llvm.org/).

Check your version with `clang-format --version`.

Format all sources in place:

```bash
git ls-files 'src/*.cpp' 'src/*.h' | xargs clang-format -i
```

Check formatting without changing files (exits non-zero if anything is off):

```bash
git ls-files 'src/*.cpp' 'src/*.h' | xargs clang-format --dry-run --Werror
```

Format only the lines you changed:

```bash
git clang-format --extensions cpp,h           # staged changes
git clang-format --extensions cpp,h master    # everything changed since master
```

`--extensions cpp,h` matters. Without it, `git clang-format` also tries to
format changed `.json` files such as the action manifests, and fails because
`.clang-format` only defines C++ rules.

`git clang-format` is a Python script that ships with LLVM, so it needs
Python 3 available as **`python3`**. The other two commands only need
`clang-format`.

**Windows:** the python.org installer only provides `python.exe`, not
`python3.exe`. The script starts with `#!/usr/bin/env python3`, and Git runs it
through its bundled shell even from cmd or PowerShell, so it fails with
`/usr/bin/env: 'python3': No such file or directory`. To fix it, add a small
wrapper to `~/bin`, which Git Bash puts on its `PATH`:

```bash
mkdir -p ~/bin
printf '#!/bin/sh\nexec python "$@"\n' > ~/bin/python3
chmod +x ~/bin/python3
```

You can also skip the wrapper and run the script with your Python directly:
`python "/c/Program Files/LLVM/bin/git-clang-format" --extensions cpp,h master`.


## Troubleshooting

- **`Could not find a package configuration file provided by "Qt6"`**: set
  `Qt6_DIR` or `CMAKE_PREFIX_PATH` to your Qt kit, as described above.
- **Windows: missing standard headers, or `cl.exe` not found**: the MSVC
  environment isn't loaded. Run `vcvars64.bat` or use a Developer shell. If
  `vcvars` prints *"'vswhere.exe' is not recognized"*, you can ignore it.
- **`/usr/bin/env: 'python3': No such file or directory` from `git clang-format`**:
  add the `python3` wrapper described in [Code formatting](#code-formatting).
- **`Configuration file(s) do(es) not support Json` from `git clang-format`**:
  pass `--extensions cpp,h`.
- **`CMake 4.1 or higher is required`**: your CMake is too old. On Linux,
  `pipx install cmake`. On Windows, update Visual Studio or install CMake
  separately.
- **Linux: `libpipewire-0.3 not found, falling back to PulseAudio`**: install
  `libpipewire-0.3-dev`. You can also ignore this if you want the PulseAudio
  backend.
- **arm64: pkg-config finds x64 libraries, or linking fails on `/usr/lib/x86_64-linux-gnu`**:
  make sure the `:arm64` development packages are installed and that you're
  using one of the `linux-arm64-*` presets, which set `PKG_CONFIG_LIBDIR`.
- **clang-format: `unknown key` or `invalid argument` for `.clang-format`**:
  your clang-format is older than 20. Upgrade it as described in
  [Code formatting](#code-formatting).
- **arm64: `QT_HOST_PATH` errors**: both `QT_HOST_PATH` (x64 Qt) and
  `QT_ARM64_DIR` (arm64 Qt) have to be exported before you configure.
