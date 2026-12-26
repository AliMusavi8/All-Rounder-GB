# Local web game setup

The development tools are separate from the game. Only the standalone HTML or the three files in `dist/` are needed to play.

| Component | Version or purpose | Location on this Mac | Approximate space |
| --- | --- | --- | --- |
| Emscripten SDK | emcc and em++ 7.0.5, including bundled Node and Python | `~/Developer/web-game/emsdk/` | 1.6 GiB |
| raylib | 6.2 sources, web build and audio | `~/Developer/web-game/raylib-web/` | 20 MiB |
| raylib web archive | Included in raylib above | `~/Developer/web-game/raylib-web/src/libraylib.web.a` | 1.32 MiB |
| Tiled | 1.12.2 map editor and exporter | `/Applications/Tiled.app`, command at `/opt/homebrew/bin/tiled` | 99 MiB |
| Original sound work files | Music production sources, optional | `~/Developer/web-game/apricot-sound/` | 16 MiB |
| C++ | Apple compiler for native tests | `/usr/bin/clang++` | Supplied by the system |
| WebAssembly and WebGL 2 | Build output and browser graphics | Current WebGL 2 browser | No separate package |

The SDK and editor sizes are rounded disk usage. The raylib archive is already included in the raylib directory total. Browser JavaScript lives in `shell.html` and the compiled glue. PNG art and Tiled maps are project files. Rebuilding from those files only requires the configured compiler, raylib, Python 3 and Tiled for changed maps. FFmpeg and Pillow are only needed to regenerate art.

Use `./build.sh` from the project directory. It loads the SDK for that shell session and builds both release formats. No changes to shell startup files are required.
