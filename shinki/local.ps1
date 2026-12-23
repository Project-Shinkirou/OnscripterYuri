$ErrorActionPreference="Stop"
Set-Location $PSScriptRoot/..
while ($true) { try { $lock=[IO.File]::Open("D:\Workspace\shinki-new-build.lock","OpenOrCreate","ReadWrite","None"); break } catch [IO.IOException] { Start-Sleep 4 } }
try {
 cmake -G Ninja -S src/onsyuri_libretro -B out -DSHINKI_KIT=D:/Workspace/.worktrees/codex/corekit-portable -DCMAKE_BUILD_TYPE=Debug "-DCMAKE_POLICY_VERSION_MINIMUM=3.5" *> config.log
 if ($LASTEXITCODE) { Get-Content config.log -Tail 16; exit 1 }
 cmake --build out -j2 --target shinki_emu_onscripter_yuri -- -k 0 *> build.log
 $result=$LASTEXITCODE
 Get-Content build.log -Tail 10
 if ($result) {exit $result}
} finally { $lock.Dispose() }
