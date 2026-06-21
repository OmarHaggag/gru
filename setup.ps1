# =============================================================================
# setup.ps1 — bootstrap GRU third-party deps on Windows (PowerShell).
#
# Clones the header-only libraries (hnswlib, nlohmann/json) into third_party\
# and prints libcurl install guidance for the common Windows toolchains.
# Re-runnable: skips deps that are already present.
#
#   powershell -ExecutionPolicy Bypass -File setup.ps1
# =============================================================================
[CmdletBinding()]
param()
$ErrorActionPreference = "Stop"
Set-Location -Path (Split-Path -Parent $MyInvocation.MyCommand.Path)

if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
    Write-Error "git not found on PATH. Install Git for Windows first."
}

New-Item -ItemType Directory -Force -Path "third_party" | Out-Null

function Clone-IfAbsent([string]$dir, [string]$url) {
    $target = "third_party/$dir"
    if (Test-Path "$target/.git") {
        Write-Host "[skip]  $target already present"
        return
    }
    Write-Host "[clone] $target <- $url"
    if (Test-Path $target) { Remove-Item -Recurse -Force $target }
    git clone --depth 1 $url $target
}

Clone-IfAbsent "hnswlib"       "https://github.com/nmslib/hnswlib.git"
Clone-IfAbsent "nlohmann_json" "https://github.com/nlohmann/json.git"

Write-Host ""
Write-Host "=== libcurl (system dependency) ==="
Write-Host "libcurl is a system library; pick ONE Windows toolchain:"
Write-Host ""
Write-Host "  * EASIEST: WSL (Ubuntu). From WSL run:"
Write-Host "        sudo apt-get install -y libcurl4-openssl-dev build-essential"
Write-Host "        bash setup.sh && make"
Write-Host "    (the Makefile and setup.sh work unchanged inside WSL)"
Write-Host ""
Write-Host "  * MSYS2 / MinGW (native):"
Write-Host "        pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-curl make"
Write-Host "        then: make"
Write-Host ""
Write-Host "  * vcpkg + CMake (native, if you switch to CMake later):"
Write-Host "        vcpkg install curl"
Write-Host ""

Write-Host "Next (in WSL): make   (builds the 'gru' binary)"