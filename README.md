# ONScripter Yuri for ShinkiEMU

Independent producer for the onscripter family. This source distribution
contains the real ONScripter Yuri engine, its libretro backend, and the
ShinkiEMU adaptation. It is a candidate, with no game compatibility claim.

Upstream is https://github.com/YuriSizuku/OnscripterYuri at
c8d053c1af1e80900974ee184d645b1bdf03bc74. The source-only baseline omits
screenshots, theme artwork, app packages, unused launchers and CI files.
See LICENSE, src/onsyuri/COPYING and individual file notices. The engine
is GPL v2, with GPL v2 or later terms in individual ONScripter files.
All gitlinks retain upstream revision pins. Changes are documented in
shinki/MODIFICATIONS.md. The supported build here requires SHINKI_KIT.

## Build

Use a dedicated checkout. Run from its root.

```sh
git submodule update --init --depth 1
git -C src/onsyuri_libretro/deps/SDL_ttf submodule update --init --depth 1 external/freetype
cmake -G Ninja -S src/onsyuri_libretro -B out -DSHINKI_KIT=/absolute/path/to/CoreKit -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build out -j2 --target shinki_emu_onscripter_yuri
python shinki/assemble.py /absolute/path/to/CoreKit native
```

Use MinGW-w64 for native Windows. CoreKit revision
b521f323d8ae3d6fedbe38d842fab1955886271f is the reference checkout.
For x86_64 Linux configure the same source with -B out/linux and
-DCMAKE_SHARED_LINKER_FLAGS=-Wl,--no-undefined, then build the same target
in out/linux. Run python3 shinki/assemble.py /absolute/path/to/CoreKit linux.
On Windows this packaging mode invokes Arch WSL for the ELF query.
The Linux save directory is under XDG_DATA_HOME or ~/.local/share.
Linux has no native embedded movie backend in this build.

For Web, use Emscripten 6.0.6 with pthread support, a private EM_CACHE,
and the tagged Manager 0.7.0 package writer. See shinki/web.ps1 for
the reference machine paths, toolchain, locking and assembly commands.
Edit paths for another machine. The result needs a cross-origin-isolated
Manager Worker. Run shinki/check_web.py with the Manager repository path.
No game, platform runtime, font, key, or release artifact is bundled.


## Browser movies

Run python shinki/pin.py PATH_TO_COREKIT to extract the reviewed git revision
to out/sdk-b521f32. The local native and Web scripts look there. For the bundled
adapter, run npm ci --prefix shinki --ignore-scripts --no-audit --no-fund,
then node shinki/bundle.mjs. The checked-in adapter is a self-contained ESM,
built from adapter.entry.js, the pinned CoreKit movie.js and unmodified
Mediabunny 1.66.8. See shinki/licenses/SOURCES.md for source access.
Use shinki/check_media.ps1 to compile the test-only driver and create short
audio/video test signals, then run shinki/check_web.py as described above.
These checks do not open games and output PCM only to a clocked null sink.
