# Start /root/DEDatalogger_test/DEDatalogger on Omega (background).
# Usage: .\run_root_datalogger_omega.ps1
#        .\run_root_datalogger_omega.ps1 -OmegaIP "192.168.10.10"

param(
    [string]$OmegaIP = "",
    [string]$Password = "admin@123"
)

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$hostFile = Join-Path $ScriptDir "omega_host.txt"
if (-not $OmegaIP -and (Test-Path $hostFile)) {
    $first = (Get-Content $hostFile -First 1).Trim()
    if ($first -and $first -notmatch "^\s*#") { $OmegaIP = $first }
}
if (-not $OmegaIP) { $OmegaIP = "192.168.10.10" }

$plink = $null
foreach ($p in @("$env:ProgramFiles\PuTTY\plink.exe", "plink.exe")) {
    if ($p -and (Test-Path $p)) { $plink = $p; break }
    $found = Get-Command $p -ErrorAction SilentlyContinue
    if ($found) { $plink = $found.Source; break }
}
if (-not $plink) { Write-Host "plink not found." -ForegroundColor Red; exit 1 }

$env:PLINK_PROTOCOL = "ssh"
Write-Host "Starting /root/DEDatalogger_test/DEDatalogger on Omega ($OmegaIP)..." -ForegroundColor Cyan
& $plink -ssh "root@$OmegaIP" -pw $Password -batch "/root/DEDatalogger_test/DEDatalogger > /tmp/DEDatalogger_root.log 2>&1 & sleep 2; ps w | grep 'DEDatalogger' | grep -v grep"
Write-Host "Log on Omega: /tmp/DEDatalogger_root.log" -ForegroundColor Gray
