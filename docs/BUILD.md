# Building All-Rounder GB

## Web release

The [Pages workflow](../.github/workflows/pages.yml) publishes `dist/`, a single-file fallback and a ZIP of the offline HTML when a push to `main` changes either release or the workflow. Run `./build.sh` after changing game code or assets and commit the rebuilt web files and standalone HTML with the source. A documentation update alone leaves the live game untouched.

The three files under **[dist/](../dist/)** belong together. The build adds a version to the JavaScript and Wasm URLs to keep cached releases in sync. Serve them with the WebAssembly MIME type `application/wasm`. Copy the standalone HTML to `dist/play.html` to include the same fallback as Pages. The launcher switches to it if a download fails or stops making progress for 20 seconds. For a local hosted test, run the following from this folder and open [the local game](http://127.0.0.1:8000/).

```sh
cp 'All-Rounder GB.html' dist/play.html
python3 -m http.server 8000 --directory dist --bind 127.0.0.1
```

The standalone HTML works without a server, account or network connection.

## Rebuild

The project uses C++17, raylib 6.2, Emscripten 7.0.5, WebAssembly, WebGL 2 and Tiled 1.12.2. The build script expects `emsdk/` and `raylib-web/src/` under `~/Developer/web-game` or the directory in `GB_SDK_ROOT`. See [local toolchain and storage](SETUP.md).

```sh
./build.sh          # both releases
./build.sh local    # offline HTML
./build.sh web      # static hosting files
./tests/check.sh    # native combat and activity tests, collision checks
```

- **src/** contains the game, quest data, rendering and audio. Browser code covers canvas input, full screen, audio unlock and saving.
- **assets/** holds the indexed PNG scenes, character sprites and two original instrumental loops. The game renders at 512 × 288 logical pixels. Landmark sheets load on demand.
- **maps/** includes editable Tiled maps and their CSV exports. Paint the Collision layer red for blocked ground and green for open ground. Every map has 448 × 252 cells of two pixels each. The build exports changed TMX files and packs the three layers into a single 42,336-byte file. The collision point is at Leo's feet. Tall foreground objects are redrawn by depth and fade when they cover his face.
- **tools/** contains the optional art generators. Run `uv run --with pillow tools/cast.py` to regenerate the sprite atlas. The map generator overwrites manually edited maps, so back up edits before running it. [Art sources](ART.md) lists the scene prompts and asset paths.
- **docs/** also contains the [raylib license](RAYLIB-LICENSE.txt).

### Browser regression tests

Use Node with `playwright-core` available and set `CHROME` to a Chromium executable. The tests use isolated browser storage and synthetic local requests. The test build exposes state for assertions, and the shipped builds omit those hooks.

```sh
node tests/release.cjs    # offline mouse, hosted touch, audio and Skardu
node tests/startup.cjs    # interrupted downloads, fallback saves and WebGL errors
node tests/save.cjs       # old saves, validation and replacement
./build.sh test
node tests/movement.cjs   # bridge, tree depth, sprint and tap movement
node tests/guides.cjs     # road locks, four guides, notes and retreat
node tests/journey.cjs    # main story from opening to ending
node tests/patches.cjs    # chests, sash reward and optional combat
node tests/tour.cjs       # all 19 quests, rewards, festival and reload
```

Test screenshots are written to **build/**. This directory is disposable and is excluded from both release formats.
