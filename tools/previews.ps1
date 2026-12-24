[CmdletBinding()]
param(
    [string] $FFmpeg = 'ffmpeg.exe',
    [string] $Python = 'python.exe',
    [string] $Encoder = 'libopenh264',
    [ValidateSet('mouse','places','playmates','watch','rise','intro','together','sounds','natural')][string[]] $Shots = @('mouse','places','playmates','watch','rise','intro','together','sounds','natural')
)
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    [void](New-Item -ItemType Directory -Path preview -Force)
    if (-not (Test-Path -LiteralPath 'build/reel.exe') -or -not (Test-Path -LiteralPath 'build/catalog.exe')) {
        throw 'Run build.ps1 -PreviewTools first.'
    }
    & .\build\catalog.exe
    if ($LASTEXITCODE) { throw 'Catalog failed' }
    if (Test-Path -LiteralPath 'build/menu.exe') {
        & .\build\menu.exe
        if ($LASTEXITCODE) { throw 'Menu tests failed' }
        Copy-Item -LiteralPath 'build/panel-0.png' -Destination 'preview/outfits.png' -Force
        Copy-Item -LiteralPath 'build/panel-1.png' -Destination 'preview/menu.png' -Force
        Copy-Item -LiteralPath 'build/panel-2.png' -Destination 'preview/settings.png' -Force
        Copy-Item -LiteralPath 'build/panel-4.png' -Destination 'preview/places.png' -Force
        Copy-Item -LiteralPath 'build/panel-5.png' -Destination 'preview/mouse.png' -Force
    }
    if ('places' -in $Shots) {
        & .\build\reel.exe album
        if ($LASTEXITCODE) { throw 'Scene preview failed' }
    }
    foreach ($name in $Shots) {
        & $Python tools/record.py $FFmpeg $name $Encoder
        if ($LASTEXITCODE) { throw "Recording failed for $name" }
        & $FFmpeg -loglevel error -nostdin -i "preview/$name.mp4" -f null NUL
        if ($LASTEXITCODE) { throw "Decoding failed for $name" }
    }
} finally {
    Pop-Location
}
