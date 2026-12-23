param(
    [ValidateSet('Release', 'Debug')]
    [string]$Configuration = 'Release'
)

$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot

if (Test-Path -LiteralPath 'C:\msys64\ucrt64\bin\g++.exe') {
    $env:Path = "C:\msys64\ucrt64\bin;$env:Path"
}
if ($env:VULKAN_SDK) {
    $env:Path = "$env:VULKAN_SDK\Bin;$env:Path"
}
foreach ($tool in @('cmake', 'ninja', 'g++', 'glslc')) {
    if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) {
        throw "Required tool is missing: $tool. See README.md."
    }
}

cmake -S . -B build -G Ninja "-DCMAKE_BUILD_TYPE=$Configuration" -DCG_BUILD_VERIFICATION=OFF -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed.' }
cmake --build build --parallel 4
if ($LASTEXITCODE -ne 0) { throw 'Build failed.' }
Write-Host "Ready: $PSScriptRoot\build\bin\$Configuration" -ForegroundColor Green
