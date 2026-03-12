# Delete the flashed (deployed) DEDatalogger files on the Omega.
# Use this to remove the test binary from /root/DEDatalogger_test or the production binary from /usr/bin.
#
# Usage:
#   .\delete_flashed_on_omega.ps1
#   .\delete_flashed_on_omega.ps1 -OmegaIP "192.168.10.10"
#   .\delete_flashed_on_omega.ps1 -OmegaIP "192.168.10.10" -Password "admin@123"
#   .\delete_flashed_on_omega.ps1 -TestOnly          # only delete /root/DEDatalogger_test (default)
#   .\delete_flashed_on_omega.ps1 -UsrBinOnly        # only delete /usr/bin/DEDatalogger
#   .\delete_flashed_on_omega.ps1 -TestOnly -UsrBinOnly   # delete both
#
# Omega IP is taken from deploy/omega_host.txt if -OmegaIP is not set.

param(
    [string]$OmegaIP = "",
    [string]$Password = "admin@123",
    [switch]$TestOnly = $true,
    [switch]$UsrBinOnly = $false
)

$ErrorActionPreference = "Continue"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path

# Resolve Omega IP
$hostFile = Join-Path $ScriptDir "omega_host.txt"
if (-not $OmegaIP -and (Test-Path $hostFile)) {
    $first = (Get-Content $hostFile -First 1).Trim()
    if ($first -and $first -notmatch "^\s*#") { $OmegaIP = $first }
}
if (-not $OmegaIP) { $OmegaIP = "192.168.10.10" }

# If neither switch set, default to TestOnly
if (-not $UsrBinOnly -and -not $TestOnly) { $TestOnly = $true }

Write-Host "==============================================" -ForegroundColor Cyan
Write-Host "  Delete flashed DEDatalogger on Omega" -ForegroundColor Cyan
Write-Host "  Omega: $OmegaIP" -ForegroundColor Cyan
Write-Host "==============================================" -ForegroundColor Cyan
Write-Host ""

# Find plink for password auth
$plink = $null
foreach ($p in @("$env:ProgramFiles\PuTTY\plink.exe", "plink.exe")) {
    if ($p -and (Test-Path $p)) { $plink = $p; break }
    $found = Get-Command $p -ErrorAction SilentlyContinue
    if ($found) { $plink = $found.Source; break }
}

$sshOpts = @("-o", "HostKeyAlgorithms=+ssh-rsa", "-o", "PubkeyAcceptedAlgorithms=+ssh-rsa", "-o", "StrictHostKeyChecking=accept-new")

function Invoke-Omega {
    param([string]$Cmd)
    if ($plink) {
        $env:PLINK_PROTOCOL = "ssh"
        & $plink -ssh "root@$OmegaIP" -pw $Password -batch $Cmd 2>&1
    } else {
        & ssh @sshOpts "root@$OmegaIP" $Cmd 2>&1
    }
}

# Stop DEDatalogger so files are not in use
Write-Host "Stopping DEDatalogger..." -ForegroundColor Yellow
Invoke-Omega "/etc/init.d/DEDatalogger stop 2>/dev/null; killall DEDatalogger 2>/dev/null; sleep 1; echo OK" | Out-Null
Write-Host ""

$deleted = @()

if ($TestOnly) {
    Write-Host "Deleting test path /root/DEDatalogger_test (flashed binary and pending_data)..." -ForegroundColor Yellow
    $out = Invoke-Omega "rm -rf /root/DEDatalogger_test 2>/dev/null; [ -d /root/DEDatalogger_test ] && echo 'FAIL' || echo 'OK'"
    if ($out -match "OK") {
        Write-Host "  Deleted /root/DEDatalogger_test" -ForegroundColor Green
        $deleted += "/root/DEDatalogger_test"
    } else {
        Write-Host "  Path not found or could not delete (may already be removed)" -ForegroundColor Gray
    }
    Write-Host ""
}

if ($UsrBinOnly) {
    Write-Host "Deleting production binary /usr/bin/DEDatalogger..." -ForegroundColor Yellow
    $out = Invoke-Omega "rm -f /usr/bin/DEDatalogger 2>/dev/null; [ -f /usr/bin/DEDatalogger ] && echo 'FAIL' || echo 'OK'"
    if ($out -match "OK") {
        Write-Host "  Deleted /usr/bin/DEDatalogger" -ForegroundColor Green
        $deleted += "/usr/bin/DEDatalogger"
    } else {
        Write-Host "  File not found or could not delete (may already be removed)" -ForegroundColor Gray
    }
    Write-Host ""
}

if ($deleted.Count -gt 0) {
    Write-Host "Done. Removed on Omega: $($deleted -join ', ')" -ForegroundColor Green
} else {
    Write-Host "Done. Nothing was removed (paths may already be missing)." -ForegroundColor Gray
}
