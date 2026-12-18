$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

# Windows / MinGW release build used for this workspace.
scons platform=windows use_mingw=yes target=template_release arch=x86_64 -j8
