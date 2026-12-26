param(
    [Parameter(Mandatory=$true)][string]$BuildDirectory,
    [Parameter(Mandatory=$true)][string]$QtBin,
    [Parameter(Mandatory=$true)][string]$Makensis
)
$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$exe = Join-Path $BuildDirectory 'Release\DesktopFlow.exe'
if (-not (Test-Path -LiteralPath $exe)) { throw "找不到 $exe" }
$dist = Join-Path $projectRoot 'dist'
New-Item -ItemType Directory -Force -Path $dist | Out-Null
Copy-Item -LiteralPath $exe -Destination (Join-Path $dist 'DesktopFlow.exe') -Force
& (Join-Path $QtBin 'windeployqt.exe') --release --no-translations --dir $dist (Join-Path $dist 'DesktopFlow.exe')
if ($LASTEXITCODE -ne 0) { throw 'windeployqt 部署失败' }
Push-Location $PSScriptRoot
try {
    & $Makensis (Join-Path $PSScriptRoot 'DesktopFlow.nsi')
    if ($LASTEXITCODE -ne 0) { throw 'NSIS 打包失败' }
} finally { Pop-Location }
