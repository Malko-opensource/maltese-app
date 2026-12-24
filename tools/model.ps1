[CmdletBinding()]
param(
    [string] $Blender = $env:BLENDER_EXE,
    [switch] $Check,
    [switch] $Portraits
)
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
$oldResources = $env:BLENDER_USER_RESOURCES
function Invoke-PupStage {
    param([string] $Tool,[string[]] $Options)
    & $Tool @Options
    if ($LASTEXITCODE -ne 0) { throw "$Tool exited with code $LASTEXITCODE" }
}
try {
    if (-not $Blender) { $Blender = (Get-Command blender.exe).Source }
    $compiler = (Get-Command g++.exe).Source
    foreach ($directory in 'build','build/blender-resources','assets','preview') {
        [void](New-Item -ItemType Directory -Path $directory -Force)
    }
    $env:BLENDER_USER_RESOURCES = (Resolve-Path -LiteralPath 'build/blender-resources').Path
    $studio = @('--background','--factory-startup','--python-exit-code','1','--python','art/studio.py','--')
    $file = @('--background','--factory-startup','art/Maltese-Retriever.blend','--python-exit-code','1','--python')
    Invoke-PupStage $Blender $studio
    Invoke-PupStage $compiler @('-std=c++20','-O2','-Wall','-Wextra','-static','tools/motion.cpp','src/life.cpp','-o','build/motion.exe')
    Invoke-PupStage '.\build\motion.exe' @()
    Invoke-PupStage $Blender ($studio+@('--demo','--save','--frame','62','--size','1600'))
    if ($Check) {
        Invoke-PupStage $Blender ($file+@('art/validate.py'))
    }
    if ($Portraits) {
        $photos = @(@(1,62,'portrait'),@(1,367,'nap'),@(2,48,'upright'),@(2,94,'wink'))
        foreach ($shot in $photos) {
            $target = 'preview/'+$shot[2]+'.png'
            Invoke-PupStage $Blender ($file+@('art/review.py','--','--scene',$shot[0],'--frame',$shot[1],'--size','1600','--samples','64','--file',$target))
        }
    }
} finally {
    $env:BLENDER_USER_RESOURCES = $oldResources
    Pop-Location
}
