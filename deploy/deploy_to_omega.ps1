# Deploy DEDatalogger binary to Omega for testing.
# Usage: .\deploy_to_omega.ps1 -OmegaIP "192.168.1.100"
# Requires: binary at DEDatalogger\Debug\DEDatalogger (from Eclipse build)
#           ssh/scp in PATH (e.g. OpenSSH or Git Bash)

param(
    [Parameter(Mandatory=$true)]
    [string]$OmegaIP
)

$ErrorActionPreference = "Stop"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$Root = Split-Path -Parent $ScriptDir
$TestDir = "/root/DEDatalogger_test"

$candidates = @(
    (Join-Path $Root "DEDatalogger\Debug\DEDatalogger"),
    (Join-Path $Root "Debug\DEDatalogger"),
    (Join-Path $Root "build\bin\DEDatalogger")
)

$Binary = $null
foreach ($c in $candidates) {
    if (Test-Path $c -PathType Leaf) {
        $Binary = $c
        break
    }
}

if (-not $Binary) {
    Write-Host "No DEDatalogger binary found. Build in Eclipse first (add ROOT_TEST_DEPLOY, then Build)."
    Write-Host "Expected locations:"
    foreach ($c in $candidates) { Write-Host "  $c" }
    exit 1
}

Write-Host "Using binary: $Binary"
Write-Host "Stopping DEDatalogger on Omega and preparing $TestDir..."
ssh "root@$OmegaIP" "mkdir -p $TestDir/pending_data; /etc/init.d/DEDatalogger stop 2>/dev/null; killall DEDatalogger 2>/dev/null; true"

Write-Host "Copying binary..."
scp $Binary "root@${OmegaIP}:${TestDir}/DEDatalogger"

Write-Host "Making executable..."
ssh "root@$OmegaIP" "chmod +x $TestDir/DEDatalogger"

Write-Host ""
Write-Host "Done. On Omega run: $TestDir/DEDatalogger"
Write-Host "To restart the normal service: ssh root@$OmegaIP '/etc/init.d/DEDatalogger start'"
