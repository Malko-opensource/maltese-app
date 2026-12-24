[CmdletBinding()]
param(
    [string] $OutputFile = 'MaltesePals.exe',
    [switch] $RefreshIcon,
    [switch] $Verify,
    [switch] $PreviewTools
)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
function Invoke-PupBuild {
    param([string] $Tool,[string[]] $Options)
    & $Tool @Options
    if ($LASTEXITCODE -ne 0) { throw "$Tool failed with code $LASTEXITCODE" }
}
try {
    [void](New-Item -ItemType Directory -Path build -Force)
    $compiler = (Get-Command 'g++.exe').Source
    $windres = (Get-Command 'windres.exe').Source
    $flags = @('-std=c++20','-O2','-Wall','-Wextra','-finput-charset=UTF-8','-static','-s')
    $common = @('-ld3d11','-lole32','-luuid','-lwindowscodecs')
    $app = @('-lgdiplus','-lshell32','-lshcore','-lgdi32','-luser32','-lwtsapi32')
    # Some MinGW releases always add a second manifest. Keep the existing
    # startup/end objects and use only our single PerMonitorV2 manifest.
    $spec = (& $compiler -dumpspecs | Select-String -Pattern '^\*endfile:$' -Context 0,1)
    $extra = @()
    if ($spec) {
        $line = $spec.Context.PostContext[0]
        $local = $line.Replace('%{!shared:%:if-exists(default-manifest.o%s)}','')
        if ($line -ne $local) {
            [IO.File]::WriteAllLines((Join-Path $PSScriptRoot 'build/end.specs'),[string[]]@('*endfile:',$local,''),[Text.Encoding]::ASCII)
            $extra += '-specs=build/end.specs'
        }
    }
    if (-not (Test-Path -LiteralPath 'assets/pups.mesh')) { throw 'First run tools/model.ps1 with Blender.' }
    Write-Host 'Compiling the Direct3D shaders and the desktop renderer'
    Invoke-PupBuild $compiler ($flags+@('tools/compile_shaders.cpp','-o','build/compile_shaders.exe','-ld3dcompiler_47'))
    Invoke-PupBuild '.\build\compile_shaders.exe' @()
    Invoke-PupBuild $windres @('-DART_ONLY','-O','coff','-i','src/assets.rc','-o','build/pups.o')
    foreach ($name in 'graphics','scenery','panel','life','audio','desktop') {
        Invoke-PupBuild $compiler ($flags+@('-municode','-c',"src/$name.cpp",'-o',"build/$name.o"))
    }
    $renderer = @('build/graphics.o','build/pups.o')
    if ($RefreshIcon -or -not (Test-Path -LiteralPath 'assets/app.ico')) {
        Invoke-PupBuild $compiler ($flags+@('tools/icon.cpp','-o','build/icon.exe')+$renderer+$common)
        Invoke-PupBuild '.\build\icon.exe' @()
    }
    Invoke-PupBuild $windres @('-O','coff','-i','src/assets.rc','-o','build/assets.o')
    $objects = @('build/desktop.o','build/graphics.o','build/scenery.o','build/life.o','build/panel.o','build/audio.o','build/assets.o')
    Invoke-PupBuild $compiler ($flags+$extra+@('-municode','-mwindows','-o',$OutputFile)+$objects+$common+$app)
    $file = Get-Item -LiteralPath $OutputFile
    & $file.FullName --check | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "Desktop check failed with code $LASTEXITCODE" }
    if ($Verify) {
        foreach ($name in 'world','mind','autonomy','social','fetch','floor','bounds','outings','mouse') {
            Invoke-PupBuild $compiler ($flags+@("tests/$name.cpp",'build/life.o','-o',"build/$name.exe"))
            Invoke-PupBuild ".\build\$name.exe" @()
        }
        Invoke-PupBuild $compiler ($flags+@('tests/audio.cpp','build/life.o','build/audio.o','build/pups.o','-o','build/audio.exe','-lole32','-luuid'))
        Invoke-PupBuild '.\build\audio.exe' @()
        Invoke-PupBuild $compiler ($flags+@('tests/mix.cpp','build/life.o','build/pups.o','-o','build/mix.exe','-lole32','-luuid'))
        Invoke-PupBuild '.\build\mix.exe' @()
        Invoke-PupBuild $compiler ($flags+@('tests/storage.cpp','-o','build/storage.exe','-lshell32'))
        Invoke-PupBuild '.\build\storage.exe' @()
        foreach ($name in 'look','menu','scenes','places','pointer','timing') {
            Invoke-PupBuild $compiler ($flags+@("tests/$name.cpp",'build/life.o','build/panel.o','build/scenery.o','-o',"build/$name.exe")+$renderer+$common+$app)
            Invoke-PupBuild ".\build\$name.exe" @()
        }
    }
    if ($PreviewTools) {
        [void](New-Item -ItemType Directory -Path preview -Force)
        foreach ($name in 'reel','catalog') {
            Invoke-PupBuild $compiler ($flags+@("tools/$name.cpp",'build/life.o','build/scenery.o','-o',"build/$name.exe")+$renderer+$common+$app)
        }
        Invoke-PupBuild '.\build\catalog.exe' @()
    }
    Write-Host "Ready - $($file.FullName) ($($file.Length) bytes)"
} finally {
    Pop-Location
}
