$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
    $toolchain = 'C:\msys64\mingw64\bin'
    $env:Path = "$toolchain;$env:Path"
    & "$toolchain\cmake.exe" -S . -B build/gui -G Ninja '-DTIMETABLEX_BUILD_GUI=ON' '-DCMAKE_CXX_COMPILER=C:/msys64/mingw64/bin/g++.exe' '-DCMAKE_PREFIX_PATH=C:/msys64/mingw64'
    if ($LASTEXITCODE -ne 0) { throw 'GUI configure failed' }
    & "$toolchain\cmake.exe" --build build/gui
    if ($LASTEXITCODE -ne 0) { throw 'GUI build failed' }
} finally { Pop-Location }
