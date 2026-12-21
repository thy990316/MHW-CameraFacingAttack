param([switch]$SkipTests, [string]$OutputDirectory = 'dist')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Push-Location -LiteralPath $root
try {
    $compiler = Join-Path $root 'tools\zig-x86_64-windows-0.14.1\zig.exe'
    if (-not (Test-Path -LiteralPath $compiler)) { throw 'Zig 0.14.1 is missing. Run scripts\Get-Dependencies.ps1 first.' }
    $minhook = Join-Path $root 'third_party\minhook-1.3.4'
    if (-not (Test-Path -LiteralPath "$minhook\include\MinHook.h")) { throw 'MinHook 1.3.4 is missing. Run scripts\Get-Dependencies.ps1 first.' }
    New-Item -ItemType Directory -Force -Path build,$OutputDirectory | Out-Null
    $dllOutput = Join-Path $OutputDirectory 'CameraFacingAttack.dll'
    $common = @('cc','-target','x86_64-windows-gnu','-std=c17','-O2','-Wall','-Wextra','-Werror','-Wno-missing-field-initializers','-fno-ident','-Isrc',"-I$minhook\include")
    $hookSources = @("$minhook\src\buffer.c","$minhook\src\hook.c","$minhook\src\trampoline.c","$minhook\src\hde\hde64.c")
    if (-not $SkipTests) {
        & $compiler @common src/core.c tests/core_tests.c -o build/core_tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'Core test compilation failed.' }
        & .\build\core_tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'Core tests failed.' }
        & $compiler @common @hookSources tests/minhook_tests.c -o build/minhook_tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'MinHook test compilation failed.' }
        & .\build\minhook_tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'MinHook integration failed.' }
    }
    & $compiler @common -shared -static src/core.c src/plugin.c @hookSources -luser32 -o $dllOutput
    if ($LASTEXITCODE -ne 0) { throw 'Plugin compilation failed.' }
    Write-Output "Built $dllOutput"
} finally { Pop-Location }
