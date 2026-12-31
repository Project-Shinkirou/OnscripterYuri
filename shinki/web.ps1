$ErrorActionPreference="Stop"
Set-Location $PSScriptRoot/..
$em = if ($env:EMSDK) { "$env:EMSDK/upstream/emscripten" } else { Split-Path (Get-Command emcc -ErrorAction Stop).Source }
$revision = python -B -c "import runpy; print(runpy.run_path('shinki/pin.py')['PIN'][:7])"
if ($LASTEXITCODE) { throw "Unable to resolve the CoreKit revision" }
$kit = (Resolve-Path "out/sdk-$revision").Path.Replace('\','/')
New-Item -ItemType Directory -Force web-build | Out-Null
$env:PATH="$em;$em/../bin;$env:PATH"
$env:EM_LLVM_ROOT=(Resolve-Path "$em/../bin").Path
$env:EM_CACHE=Join-Path (Get-Location) 'web-build/private-cache'
$env:EM_PORTS=Join-Path (Get-Location) 'web-build/private-ports'
$env:EM_BINARYEN_ROOT=(Resolve-Path "$em/..").Path
Remove-Item Env:EM_FROZEN_CACHE -ErrorAction SilentlyContinue
$env:EMCC_USE_NINJA='1'
$env:EMCC_CORES=2
$env:BINARYEN_CORES=2
$lock=[IO.File]::Open((Join-Path $PWD "web-build/build.lock"),"OpenOrCreate","ReadWrite","None")
try {
 if (!(Test-Path "$env:EM_CACHE/sysroot/lib/wasm32-emscripten/crtbegin-mt.o")) {
 & "$em/embuilder.exe" build crtbegin-mt *> web-cache.log
 if ($LASTEXITCODE) { Get-Content web-cache.log -Tail 10; exit 1 }
 }
 cmake -G Ninja -S src/onsyuri_libretro -B web-build -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY "-DCMAKE_TOOLCHAIN_FILE=$em/cmake/Modules/Platform/Emscripten.cmake" "-DSHINKI_KIT=$kit" "-DCMAKE_POLICY_VERSION_MINIMUM=3.5" *> web-config.log
 if ($LASTEXITCODE) { Get-Content web-config.log -Tail 15; exit 1 }
 cmake --build web-build -j2 --target shinki_emu_onscripter_yuri -- -k 3 *> web-build.log
 if ($LASTEXITCODE) { Get-Content web-build.log -Tail 10; exit 1 }
 $manager = if ($env:SHINKI_WEB_MANAGER) { $env:SHINKI_WEB_MANAGER } else { "../ShinkiEMU" }
 python shinki/assemble.py $kit web $manager
 if ($LASTEXITCODE) {exit 1}
} finally { $lock.Dispose() }
