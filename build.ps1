param(
    [string]$Godot = $env:GODOT,
    [string]$Gcc = 'C:\msys64\ucrt64\bin\gcc.exe',
    [switch]$Test
)
$ErrorActionPreference = 'Stop'
if (!$Godot) {
    $Godot = "$HOME\Downloads\Godot_v4.8-stable_win64.exe\Godot_v4.8-stable_win64_console.exe"
    if (!(Test-Path -LiteralPath $Godot)) { $Godot = 'godot' }
}
if (!(Test-Path -LiteralPath $Gcc) -and $Gcc -eq 'C:\msys64\ucrt64\bin\gcc.exe') { $Gcc = 'gcc' }
$Godot = (Get-Command $Godot -CommandType Application).Source
$Gcc = (Get-Command $Gcc -CommandType Application).Source
function Invoke-Checked([string]$Program, [string[]]$Options) {
    & $Program @Options
    if ($LASTEXITCODE -ne 0) { throw "$Program failed with exit code $LASTEXITCODE" }
}
$oldPath = $env:Path
$oldAppData = $env:APPDATA
$oldLocal = $env:LOCALAPPDATA
Push-Location $PSScriptRoot
try {
    $env:Path = "$(Split-Path $Gcc);$oldPath"
    New-Item -ItemType Directory -Force build,bin | Out-Null
    Set-Content build/.gdignore -Value ''
    $env:APPDATA = "$PSScriptRoot\build\appdata"
    $env:LOCALAPPDATA = "$PSScriptRoot\build\local"
    Push-Location build
    try { Invoke-Checked $Godot @('--headless','--dump-gdextension-interface') }
    finally { Pop-Location }

    $flags = @('-std=c17','-Wall','-Wextra','-Werror','-O2','-Ibuild','-Isrc')
    $dll = $flags + @('-shared','src/game.c','src/godot.c','src/ui.c','src/audio.c','-o','bin/midnight.dll')
    if ($Test) {
        Invoke-Checked $Gcc ($flags + @('src/game.c','tests/test_game.c','-o','build/test_game.exe'))
        Invoke-Checked "$PSScriptRoot\build\test_game.exe" @()
        try {
            Invoke-Checked $Gcc ($dll + '-DSMOKE_TEST')
            Invoke-Checked $Godot @('--headless','--import','--quiet')
            $oldRoute = $env:MIDNIGHT_TEST_ROUTE
            try {
                foreach ($route in 0..4) {
                    $env:MIDNIGHT_TEST_ROUTE = "$route"
                    $log = & $Godot --headless --quit-after 500 2>&1
                    $log | Out-Host
                    if ($LASTEXITCODE -or !($log -match 'Godot smoke PASS') -or ($log -match 'ERROR:|midnight:')) {
                        throw "Godot smoke test failed on route $route"
                    }
                }
            } finally {
                $env:MIDNIGHT_TEST_ROUTE = $oldRoute
            }
        } finally {
            Invoke-Checked $Gcc $dll
        }
    } else {
        Invoke-Checked $Gcc $dll
    }
    Invoke-Checked $Godot @('--headless','--import','--quiet')
    Invoke-Checked $Godot @('--headless','--quit-after','3')
    Write-Host 'Ready. Launch with play.cmd.'
} finally {
    $env:Path = $oldPath
    $env:APPDATA = $oldAppData
    $env:LOCALAPPDATA = $oldLocal
    Pop-Location
}
