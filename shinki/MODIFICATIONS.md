# ONScripter Yuri standalone candidate

Source is YuriSizuku/OnscripterYuri master c8d053c1af1e80900974ee184d645b1bdf03bc74
(libretro reports 0.7.4+2). The repository ships GPL v2 and individual source
notices. Preserve them and supply corresponding source for any redistribution.
The six gitlinks pin SDL, SDL_image, SDL_mixer, SDL_ttf, bzip2 and Lua. Also
initialize SDL_ttf/external/freetype at d3a395b5fe515fd5c31d263bfc03fd85dd381a8f.
SDL components carry zlib notices, Lua MIT, bzip2 its own COPYING and FreeType
FTL/GPL. Review embedded codecs, cursor and complete source offer before release.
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
| Saves | Explicit setArchivePath and setSaveDir replace process chdir. Native path under LOCALAPPDATA/ShinkiEMU/onscripter-yuri keyed by canonical game path. Browser /save maps to .shinki/onscripter-yuri/. | Lua and other direct file operations are not sandboxed. Save round trip and non-ASCII paths unverified. |
| Text | Original GBK, Shift-JIS and UTF-8 option code, SDL_ttf/FreeType. GBK default. | Manager runtime option editing and captions absent. User game font required. |
| Graphics and input | Original software SDL libretro framebuffer XRGB8888, pointer/joypad and polled keyboard transitions enter CoreKit. | Render, pause, focus, joypad and touch untested. GLES and independent movie backends are outside upstream libretro build. |
| Sound | Upstream WAV, minimp3, STB Vorbis. SDL mixer runs on retro_run ticks with 44100 Hz stereo S16 PCM and no detached audio producer. | PCM continuity and device teardown untested. CoreKit native bridge uses WinMM. No game sessions or audio opened here. |
| Web | Emscripten pthread build, CoreKit browser and libretro bindings, Worker adapter and bounded 1 GiB memory mount. | Needs isolated origin, pthread boot, save flushing and Worker validation. |
| Other platforms | Upstream launcher sources unchanged. | CoreKit libretro CMake currently provides only Windows and Emscripten. Linux, macOS, mobile and consoles require a portable host backend. |

## Local workflow

Manager tag 0.7.0 pins e1de471b7ae6c54a6c1e7fe1b9f1f27cec92d922.
Local SDK c727bf162d479431254d859184dfad5d27778a6a also uses ABI 4 layout
53484b4900040002. The local PowerShell scripts use a shared exclusive build
lock, Ninja -j2 and local paths. Initialize submodules first. Upstream CMake
copies three SDL headers into the SDL checkout and generates bz_version.h.
Use a dedicated checkout. Run shinki/local.ps1 and python shinki/assemble.py
COREKIT native. check.py queries the actual DLL without starting a game.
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
depends on installed MCI codecs. The new files passed MinGW syntax checks.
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

* CoreKit Source/SDK/shinki-emu-libretro/CMakeLists.txt currently rejects
  native hosts outside WIN32. bridge.cpp lines 20-21, 65-67, 289-301,
  420-425 and 526-534 couple non-Web exports and the clock to WinMM.
  Add a portable visibility macro and reuse SDK PCM/null sink handling for
  non-Windows and headless sessions. Preserve the existing clock thread,
  frame leases, input state and Web pump. Enable PIC modules per supported
  native toolchain and transport the host save root to RetroProducer.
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

CoreKit 15f329c33caa331a643a5fb3f138f2b5833faded, browser movie.cpp
and bundled movie.js. The new SDK pin supersedes the previous build pin.
Mediabunny 1.66.8 (MPL-2.0), sources and notices in shinki/licenses.
The adapter copies only the validated, bounded movie name off the SAB
before TextDecoder and passes decoder packets directly into shared memory.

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
