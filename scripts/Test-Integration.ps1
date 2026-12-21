$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Push-Location -LiteralPath $root
try {
    $compiler = Join-Path $root 'tools\zig-x86_64-windows-0.14.1\zig.exe'
    $minhook = Join-Path $root 'third_party\minhook-1.3.4'
    New-Item -ItemType Directory -Force -Path build/integration | Out-Null
    $common = @('cc','-target','x86_64-windows-gnu','-std=c17','-O2','-Wall','-Wextra','-Werror','-Wno-missing-field-initializers','-fno-ident','-Isrc',"-I$minhook\include")
    $hookSources = @("$minhook\src\buffer.c","$minhook\src\hook.c","$minhook\src\trampoline.c","$minhook\src\hde\hde64.c")
    & $compiler @common -shared -static -DCFA_TEST_INPUT src/core.c src/plugin.c -luser32 -o build/integration/CameraFacingAttack.dll
    if ($LASTEXITCODE -ne 0) { throw 'Integration DLL compilation failed.' }
    & $compiler @common -Wno-unused-parameter tests/integration_host.c -o build/integration/MonsterHunterWorld.exe
    if ($LASTEXITCODE -ne 0) { throw 'Integration host compilation failed.' }
    & $compiler @common -shared @hookSources tests/peer_update_hook.c -o build/integration/PeerUpdateHook.dll
    if ($LASTEXITCODE -ne 0) { throw 'Peer hook fixture compilation failed.' }
    Push-Location -LiteralPath build/integration
    try {
        foreach ($scenario in @('none','peer-first','peer-after','peer-prepared-before')) {
            if (Test-Path -LiteralPath 'CameraFacingAttack.log') { Remove-Item -LiteralPath 'CameraFacingAttack.log' }
            & .\MonsterHunterWorld.exe $scenario
            if ($LASTEXITCODE -ne 0) { throw "Synthetic host integration failed for $scenario." }
        }
    } finally { Pop-Location }
} finally { Pop-Location }
