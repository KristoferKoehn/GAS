$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

# Windows / MinGW debug build used for this workspace. On Linux or macOS
# omit use_mingw=yes and pass platform=linux or platform=macos.
scons platform=windows use_mingw=yes target=template_debug arch=x86_64 -j8
