param(
    [string]$BuildDirectory,
    [string]$Generator,
    [switch]$BuildOnly
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
if (-not $BuildDirectory) {
    $BuildDirectory = Join-Path $repo '.build/windows-vs2026'
    $previousBuild = Join-Path $repo '.build/windows-vs2022'
    if (!(Test-Path (Join-Path $BuildDirectory 'CMakeCache.txt')) -and
        (Test-Path (Join-Path $previousBuild 'CMakeCache.txt'))) {
        $BuildDirectory = $previousBuild
    }
}
$BuildDirectory = [IO.Path]::GetFullPath($BuildDirectory)
$configuration = 'RelWithDebInfo'
$preview = Join-Path $BuildDirectory "$configuration/KiboUiPreview.exe"
$process = Get-Process -Name KiboUiPreview -ErrorAction SilentlyContinue |
    Where-Object { $_.Path -eq $preview }
if ($process) {
    throw 'Close the Kibo UI Preview window before rebuilding it.'
}
if (!(Test-Path (Join-Path $BuildDirectory 'CMakeCache.txt'))) {
    if (-not $Generator) {
        $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
        if (Test-Path -LiteralPath $vswhere) {
            $version = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationVersion
            if ($version -like '18.*') { $Generator = 'Visual Studio 18 2026' }
            if ($version -like '17.*') { $Generator = 'Visual Studio 17 2022' }
        }
        if (-not $Generator) { throw 'Install Visual Studio 2022 or 2026 with Desktop development with C++, or specify -Generator.' }
    }
    & cmake -S $repo -B $BuildDirectory -G $Generator -A x64
    if ($LASTEXITCODE -ne 0) { throw 'Could not configure Kibo UI Preview.' }
}
& cmake --build $BuildDirectory --config $configuration --target kibo_ui_preview --parallel 4
if ($LASTEXITCODE -ne 0) { throw 'Could not build Kibo UI Preview.' }

if ($BuildOnly) { Write-Output $preview; return }
Start-Process -FilePath $preview -WindowStyle Normal

\n