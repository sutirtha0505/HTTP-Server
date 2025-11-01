
HTTPServer (microhttpd)

Small cross-platform HTTP server using libmicrohttpd. Serves static files from the `web/` directory and exposes a tiny JSON status endpoint at `/api/status`.

This README explains how to build and run the project on macOS, Linux and Windows (using vcpkg). The project uses CMake (minimum 3.15) and expects libmicrohttpd available from the system package manager (Homebrew/apt) or vcpkg on Windows.

## Requirements

- CMake >= 3.15
- A C compiler (gcc/clang/Visual Studio)
- libmicrohttpd development files
- pkg-config (on macOS and Linux)

Platform-specific notes:

- macOS (Apple Silicon / Intel): Homebrew
- Linux: use your distribution package manager (apt/yum/pacman)
- Windows: recommended to use vcpkg

## Install dependencies

macOS (Homebrew):

```bash
# Install CMake, pkg-config and libmicrohttpd
brew install cmake pkg-config libmicrohttpd
```

Linux (Debian/Ubuntu example):

```bash
sudo apt update
sudo apt install -y build-essential cmake pkg-config libmicrohttpd-dev
```

Windows (recommended using vcpkg):

1. Install vcpkg and bootstrap it (see https://github.com/microsoft/vcpkg).
2. Install libmicrohttpd via vcpkg:

```powershell
# from vcpkg root
./vcpkg install libmicrohttpd:x64-windows
# or for static CRT or different triplet use the triplet name you need
```

3. Either set the environment variable `VCPKG_ROOT` to the vcpkg folder, or pass the toolchain file to CMake:

```powershell
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake
```

The `CMakeLists.txt` included in this repository will try to detect:

- On Unix-like systems: `pkg-config` (Homebrew or system) to find libmicrohttpd
- On Windows: an imported vcpkg package `unofficial-libmicrohttpd` (the project expects this target when available)

## Build

From project root:

```bash
# create build directory and configure
cmake -S . -B build
# build
cmake --build build
```

Notes:

- If CMake can't find libmicrohttpd on macOS, make sure `pkg-config` knows where Homebrew installs packages. On Apple Silicon Homebrew often lives at `/opt/homebrew` and `pkg-config` should pick that up automatically. If not, set `PKG_CONFIG_PATH`:

```bash
export PKG_CONFIG_PATH="/opt/homebrew/lib/pkgconfig:$PKG_CONFIG_PATH"
cmake -S . -B build
```

- On Windows if you used a custom triplet or vcpkg location, pass `-DCMAKE_TOOLCHAIN_FILE=...` when configuring.

## Run

After a successful build the binary is at `build/bin/HTTPServer`.

```bash
# run (default port 8080)
./build/bin/HTTPServer

# run on a different port (e.g., 3000)
./build/bin/HTTPServer 3000
```

The server serves static files from the `web/` folder by default. Available endpoints (example):

- `/` → serves `web/index.html`
- `/hello` → serves `web/hello.html`
- `/test` → serves `web/test.html`
- `/api/status` → returns a small JSON status `{ "status": "running", "server": "microhttpd", "version": "1.0" }`

Open a browser and navigate to `http://localhost:8080/` (or whichever port you used).

## Project structure

```
CMakeLists.txt
include/
	http_server.h      # server API
src/
	main.c             # program entry, signal handling
	http_server.c      # server implementation, file serving
web/                 # static assets served by the server
	index.html
	hello.html
	test.html
	404.html
build/               # out-of-source build directory (generated)
```

## Troubleshooting

- CMake can't find libmicrohttpd:
	- On macOS: ensure `brew install libmicrohttpd` was run and `pkg-config` can find the `.pc` file (see `PKG_CONFIG_PATH`).
	- On Linux: install `libmicrohttpd-dev` (Debian/Ubuntu) or the equivalent package for your distro.
	- On Windows: ensure vcpkg installed `libmicrohttpd` and the toolchain file is passed or `VCPKG_ROOT` is set.

- Linker error "library 'microhttpd' not found": ensure the library directory is visible to the linker (`pkg-config --libs libmicrohttpd` shows `-L` path). You can export `LIBRARY_PATH` or adjust `PKG_CONFIG_PATH` if necessary.

- If the server cannot bind to a port <1024 on Unix-like systems, run as root or use a port >=1024.

## Development notes

- The web UI is simple static HTML in `web/` — to change the pages just edit those files.
- `http_server.c` loads files into memory and serves them, with basic MIME detection in `get_mime_type()`.
- `http_server_start()` accepts `root_dir` to change the directory to serve from.

## Example quick start (macOS / Linux)

```bash
# install dependencies (macOS example)
brew install cmake pkg-config libmicrohttpd

# configure and build
cmake -S . -B build
cmake --build build

# run
./build/bin/HTTPServer
```

## License

This project is licensed under the GNU General Public License version 2 (GPL-2.0).

You should find the full text of the license in the `LICENSE` file included at the repository root.

SPDX: GPL-2.0-only

---