# ONScripter Yuri standalone candidate

## 0.7.6-shinki-2 candidate

Upstream v0.7.6 (`ec954a3475c3bf41517d0bdb84f48cd28c0f4f72`) is the
nearest stable tag of `c8d053c1af1e80900974ee184d645b1bdf03bc74`.
Verify in YuriSizuku/OnscripterYuri with `git merge-base --is-ancestor
v0.7.6 c8d053c1af1e80900974ee184d645b1bdf03bc74`. The older libretro
version string is retained as upstream metadata. The first Shinki
release and its tag remain unchanged.

Compare `git ls-tree -r` for that upstream commit and the adapter baseline
`f0cca55ba89cdd3af9de557682262115480b7cb5` under `src/onsyuri` and
`src/onsyuri_libretro`. Of 110 upstream entries, 97 match by object ID,
12 have adapter edits and only `cursor_png.h` is omitted. Revision 2
adjusts the embedded SDL configuration for Darwin. No script opcodes
or command branches were changed.

The embedded libretro player resolves `default.ttf` under the selected
game root, including the browser's private /game mount. It leaves the
host process working directory unchanged. The Web link exports
`UTF8ToString` so a rejected open can report the CoreKit error without
aborting the Worker.

Android uses the NDK static C++ runtime and API 28. macOS selects one
architecture per job. Both use the libretro software framebuffer, Manager
PCM and timing, input and caption callbacks. Saves prefer Manager's
data directory and retain the per-game hash. No native movie decoder,
GPU layers, asset upscaling or independent internal resolution support
is added here. These targets require device or native execution for
game-open, rendering, input, storage and audio acceptance. iOS and
OpenHarmony still lack signed-host integration for this producer.

## Source baseline

Source is YuriSizuku/OnscripterYuri master c8d053c1af1e80900974ee184d645b1bdf03bc74
(libretro reports 0.7.4+2). The repository ships GPL v2 and individual source
notices. Preserve them and supply corresponding source for any redistribution.
The six gitlinks pin SDL, SDL_image, SDL_mixer, SDL_ttf, bzip2 and Lua. Also
initialize SDL_ttf/external/freetype at d3a395b5fe515fd5c31d263bfc03fd85dd381a8f.
SDL components carry zlib notices, Lua MIT, bzip2 its own COPYING and FreeType
FTL/GPL. Review embedded codecs and complete source offer before release. The standalone cursor asset is excluded.
No ROMs, fonts, games or keys included.

## Source coverage and changes

Run python shinki/coverage.py for the line-indexed command and conditional
inventory in coverage.tsv. It records static implementation locations only.
The libretro source list is authoritative for compiled features. Standalone
onscripter_main.cpp, the upstream web page, platform launchers and tools
are outside the Manager module. Native ONScripter, ScriptParser, ScriptHandler,
readers, Lua, 1-byte text, custom layer effects and built-ins stay upstream.

| Area | Candidate path | Evidence still needed |
| --- | --- | --- |
| Detection | onscripter-yuri in onscripter, directory only. Ordered script selection. Read-only label check for 0.txt/00.txt. Binary detection relies on Manager family validation and nonempty files. | Multi-file text labels, nonstandard scripts and nt2/nt3 detection. No key table support. |
| VM | libretro game thread executes original labels. Session owns the engine, including the two built-in layers. Engine exits are caught at the adapter boundary. | Cancellation during blocking commands, script errors, repeat open and teardown. |
| Saves | Explicit setArchivePath and setSaveDir replace process chdir. Native path under LOCALAPPDATA/ShinkiEMU/onscripter-yuri keyed by canonical game path. Linux uses XDG_DATA_HOME or ~/.local/share. Browser /save maps to .shinki/onscripter-yuri/. | Lua and other direct file operations are not sandboxed. Save round trip and non-ASCII paths unverified. |
| Text | Original GBK, Shift-JIS and UTF-8 option code, SDL_ttf/FreeType. GBK default. | Manager setting UI and live caption accuracy unverified. User game font required. |
| Graphics and input | Original software SDL libretro framebuffer XRGB8888, pointer/joypad and polled keyboard transitions enter CoreKit. | Render, pause, focus, joypad and touch untested. GLES and independent movie backends are outside upstream libretro build. |
| Sound | Upstream WAV, minimp3, STB Vorbis. SDL mixer runs on retro_run ticks with 44100 Hz native or 48000 Hz Web stereo S16 PCM and no detached audio producer. | PCM continuity and device teardown untested. CoreKit Windows bridge uses WinMM. No game sessions or audio opened here. |
| Web | Emscripten pthread build, CoreKit browser and libretro bindings, Worker adapter and bounded 1 GiB memory mount. | Isolated origin required. Gameplay pthread startup and save flushing unverified. |
| Other platforms | Upstream launcher sources unchanged. | CoreKit libretro CMake currently provides Windows, Linux and Emscripten. macOS, mobile and consoles require a portable host backend. |

## Local workflow

Manager tag 0.7.0 pins e1de471b7ae6c54a6c1e7fe1b9f1f27cec92d922.
Local SDK 3ba9bdbf92c73ce9da0954f90c7561cdd728201b also uses ABI 4 layout
53484b4900040002. The local PowerShell scripts use a shared exclusive build
lock, Ninja -j2 and local paths. Initialize submodules first. Upstream CMake
copies three SDL headers into the SDL checkout and generates bz_version.h.
Use a dedicated checkout. Run shinki/local.ps1 -CoreKit <full-pinned-checkout> for the native candidate. check.py queries the actual DLL without starting a game.
shinki/web.ps1 uses the installed Emscripten SDK and assembles Worker payloads.
Only publish after review of the resulting receipts, dependencies and tests.

No matching script or archive in E:/Games. No synthetic game or headless
playthrough. Before any headless runtime tests, use an isolated save profile
and a verified clocked null backend. Probe and ABI queries do not open audio.
Coordinator owns producer and runtime catalog records, family changes for
unsupported variants, and browser-portable-v1 publication. No shared edits.
## Local validation checkpoint

Manager tag 0.7.0 resolves to 7adbee3900d7bdc53e78d1cd34730be0cc73b5e2.
The v2 manifest and family match the distribution and probe sources at that tag.
Windows x64 was built by Ninja -j2 under the shared exclusive lock with MinGW
GCC 15.2.0. CoreKit names the Windows ABI target x86_64-pc-windows-msvc.
The DLL imports Windows system and UCRT libraries only. Its exported query
returned size 72, version 4, layout 0x53484b4900040002, seven populated
callbacks and v1 probe, CPU frame and session control tables. No Manager
0.7.0 executable was located in the checked build directories. The available
0.6.1 host was not substituted. Actual Manager installation and game open
remain unverified.

Emscripten 6.0.6 with SDK clang 24 passed -pthread -fexceptions -fsyntax-only
for producer.cpp, CoreKit bridge.cpp and browser.cpp. The initial CMake
header check began building system libc with the default LLVM installation.
Stopped that configure job. The revised script uses the bundled toolchain,
static try-compile and frozen cache. A real producer link preflight failed
on missing sysroot/lib/wasm32-emscripten/crtbegin-mt.o. This was the initial failure. See the private-cache validation below.

## Follow-up after native package c56fd390

The initial native build was limited to installation checks. The new
Windows candidate calls WinMM MCI with a typed path confined to the game root,
no command line and an explicit media device. Separate-window audio requires
SHINKI_ONSYURI_EXTERNAL_VIDEO=1 for interactive use. It defaults off. Availability
depends on installed MCI codecs. The new files were compiled and linked with MinGW.
The updated Windows playback path has not undergone a gameplay test.

The original glyph decoder feeds UTF-8 dialogue only for lookback text.
The game thread writes a mutex-protected page. The frontend tick drains the
latest page through shinki_retro_redraw and CoreKit owns caption timing.
Page clear, explicit newlines, input history and per-session engine ownership
are handled here. Runtime selection before each open uses the existing upstream
encoding choices GBK, SHIFTJIS and UTF-8. Windows reads SHINKI_ONSYURI_ENCODING
and Web reads host.settings.onsyuri_script_encoding. The Manager setting UI
is unverified. No mid-script decoder change. Worker reuse clears private game
and save copies only after the prior session closes. Tests require real games
for text accuracy, save restore, repeated play and exit transitions.

The Emscripten 6.0.6 toolchain defines crtbegin_mt in tools/system_libs.py.
Its input is system/lib/pthread/emscripten_tls_init.c. It is a system object,
not an external port. The private cache and ports directories live under
web-build. embuilder build crtbegin-mt generated the missing object. The actual
link selects other matching multithread libraries. Use shinki/web.ps1 then
python shinki/check_web.py D:/Workspace/ShinkiEMU to exercise the packaged
0.7.0 Worker loader both without and with cross-origin isolation.

## Coordination requests

* Source/SDK/shinki-emu-libretro/CMakeLists.txt rejects macOS, mobile
  and console targets. Add corresponding toolchain targets and verify
  bridge.cpp host PCM, thread lifecycle and save-root integration.
* The same bridge currently initializes options from producer defaults
  and core declarations. Expose a typed per-open configuration override
  before retro_init and advertise the field in describe. Retain the SDK
  caption service. The family remains onscripter, with a distinct producer.
* Source/SDK/shinki-emu-sdk/src/video.rs has Rust media support. There is
  no corresponding libretro producer handle for file playback with frame,
  audio, skip and cancel callbacks. Expose it centrally for embedded movies.
  The upstream WEB branch requires a page-level playVideoWeb and cannot run
  in a Manager Worker. The upstream USE_SMPEG path expects SDL 1 overlays.
  Neither is activated in the SDL2 Worker candidate. This limitation applies to the initial Web package. See the next revision below.


## Verified Web package

The 6.0.6 toolchain built the linked engine and private pthread libraries
with EMCC_USE_NINJA=1, EMCC_CORES=2 and BINARYEN_CORES=2. This avoids
Windows command length limits on libc. Use an archive suffix for the
libretro target. Disable the unavailable pthread_setname_np optional call.
The Worker bootstrap uses a module-local Blob for the SDK's thread script.
CoreKit receives the actual shared memory imported by the module.

For the installation check place the official ShinkiEMU-Manager-0.7.0-web.zip
and manager-web.json release assets in web-build. The checker verifies the
Manager digest and pinned source commit, all producer hashes and source SHA,
then calls the released catalog.install and core-loader.instantiate in a
fresh headless Chrome Worker on loopback. The normal-origin negative case
was rejected for missing isolation. The isolated case loaded the adapter,
SharedArrayBuffer, ABI 4 layout 2 and complete function table. This checks
package installation and loading, not persistent UI inventory or games.
No game data, save files or audio sessions were opened.


## 0.1.1 movie candidate

CoreKit b521f323d8ae3d6fedbe38d842fab1955886271f, browser movie.cpp
and bundled movie.js. The new SDK pin supersedes the previous build pin.
Mediabunny 1.66.8 (MPL-2.0), sources and notices in shinki/licenses.
CoreKit handles SAB-backed paths. installMovie receives Mediabunny AudioResampler
for conversion to 48 kHz stereo, including mono 44.1 kHz AAC.

Original playAVI and playMPEG command entry points preserve the no-video,
click, loop and SDL quit behavior. Read only exact, granted relative paths.
Standalone MP4 is fetched through Manager readAt, outside the MEMFS mount.
No archive movie extraction, filename substitution, seek, arbitrary AVI,
external subtitle stream, async or position commands are added. Decoder
support depends on browser codecs. The upstream stopBGM and repaint paths
stay in the engine. Only actual dialogue glyphs feed the caption service.
A cancelled session closes the decoder before joining the engine thread.
The command waits on its own script thread. The Worker checks a bounded
packet budget on the libretro tick, presents BGRA at source timestamps,
and sends stereo s16 at 48 kHz to CoreKit, including final packet tails.
Web SDL audio and the reported libretro sample rate both use 48 kHz.
Native playback is unchanged and opt-in. No game compatibility assertion.

A direct isolated Chrome Worker test of the new adapter with SAB, real
FFmpeg H.264/AAC and silent MP4 signals yielded 24 frames and 48128 stereo
sample pairs, and 24 frames and zero samples respectively. It rejected a
short read and polling a cancelled handle. See shinki/check_web.py for the
additional release installer and C++ driver checks. Tests use a clocked
PCM sink and no game files. The dedicated test signals are never packaged.

## Native CoreKit candidate checks

The `shinki` branch uses the CoreKit read-only candidate workflow. A pull
request checks Linux x64. Manual validation also runs Windows x64. The bridge
provides desktop native and Emscripten backends. This workflow covers only the
two native backends. Web still uses the separate local Worker checks above.

Initialize the six top-level gitlinks with `git submodule update --init`.
Set `SHINKI_COREKIT_ROOT` to an unmodified checkout of the workflow's CoreKit
commit. Use Ninja, CMake and GCC (MinGW-w64 on Windows), Python 3.11 or newer
and Rust stable. From the adapter checkout run the matching command:

~~~sh
python .shinki/core-ci.py --target x86_64-unknown-linux-gnu --mode standalone --out out/ci-input
python .shinki/core-ci.py --target x86_64-pc-windows-msvc --mode standalone --out out/ci-input
~~~

The entry point initializes the pinned nested FreeType gitlink. The locked
Cargo library invokes CMake in a private source copy so the SDL and bzip2
configuration steps do not modify the input repositories. The producer emits
the linked library path and notices in Cargo OUT_DIR/core-build.json and
queries its ABI without opening a game or audio device. CoreKit resolves the
native and license closure from the corresponding cargo.jsonl.

The native and browser candidates use a common CoreKit verifier. The adapter
package ID stays `onscripter-yuri` for the Project-Shinkirou/OnscripterYuri
source subset. Manual verification never publishes. A release requires
all three targets and their matching, tracked source attribution.
