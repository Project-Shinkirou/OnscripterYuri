$ErrorActionPreference="Stop"
Set-Location $PSScriptRoot/..
$em='D:/Scoop/User/apps/emscripten/current/upstream/emscripten'
$env:PATH="$em;$em/../bin;$env:PATH"
$env:EM_LLVM_ROOT=(Resolve-Path "$em/../bin").Path
$env:EM_CACHE=Join-Path (Get-Location) 'web-build/private-cache'
$env:EM_PORTS=Join-Path (Get-Location) 'web-build/private-ports'
$env:EM_BINARYEN_ROOT=(Resolve-Path "$em/..").Path
Remove-Item Env:EM_FROZEN_CACHE -ErrorAction SilentlyContinue
$env:EMCC_USE_NINJA='1'
$env:EMCC_CORES=2
$env:BINARYEN_CORES=2
$kit='D:/Workspace/.worktrees/codex/corekit-portable'
while ($true) { try { $lock=[IO.File]::Open("D:\Workspace\shinki-new-build.lock","OpenOrCreate","ReadWrite","None"); break } catch [IO.IOException] { Start-Sleep 5 } }
try {
 if (!(Test-Path "$env:EM_CACHE/sysroot/lib/wasm32-emscripten/crtbegin-mt.o")) {
 & "$em/embuilder.exe" build crtbegin-mt *> web-cache.log
 if ($LASTEXITCODE) { Get-Content web-cache.log -Tail 10; exit 1 }
 }
 cmake -G Ninja -S src/onsyuri_libretro -B web-build -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY "-DCMAKE_TOOLCHAIN_FILE=$em/cmake/Modules/Platform/Emscripten.cmake" "-DSHINKI_KIT=$kit" "-DCMAKE_POLICY_VERSION_MINIMUM=3.5" *> web-config.log
 if ($LASTEXITCODE) { Get-Content web-config.log -Tail 15; exit 1 }
 cmake --build web-build -j2 --target shinki_emu_onscripter_yuri -- -k 3 *> web-build.log
 if ($LASTEXITCODE) { Get-Content web-build.log -Tail 10; exit 1 }
 python shinki/assemble.py $kit web D:/Workspace/ShinkiEMU
 if ($LASTEXITCODE) {exit 1}
} finally { $lock.Dispose() }
