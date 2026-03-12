# Run flow test manually on Omega via SSH or plink (password).
# Verifies: send if up, else save to CSV; when up send from CSV FIFO.
# Usage: .\test_flow_manual.ps1
#        .\test_flow_manual.ps1 -OmegaIP "192.168.10.10"

param(
    [string]$OmegaIP = "192.168.10.10",
    [string]$Password = "admin@123"
)

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$hostFile = Join-Path $ScriptDir "omega_host.txt"
if (Test-Path $hostFile) {
    $first = (Get-Content $hostFile -First 1).Trim()
    if ($first -and $first -notmatch "^\s*#") { $OmegaIP = $first }
}

$shPath = Join-Path $ScriptDir "test_flow_manual.sh"
if (-not (Test-Path $shPath)) {
    Write-Host "test_flow_manual.sh not found in deploy folder." -ForegroundColor Red
    exit 1
}

Write-Host "Running flow test on Omega ($OmegaIP)..." -ForegroundColor Cyan
Write-Host ""

$plink = $null
foreach ($p in @("$env:ProgramFiles\PuTTY\plink.exe", "plink.exe")) {
    if ($p -and (Test-Path $p)) { $plink = $p; break }
    $found = Get-Command $p -ErrorAction SilentlyContinue
    if ($found) { $plink = $found.Source; break }
}
$pscp = if ($plink) { [System.IO.Path]::Combine([System.IO.Path]::GetDirectoryName($plink), "pscp.exe") } else { $null }

if ($plink -and (Test-Path $pscp)) {
    $env:PLINK_PROTOCOL = "ssh"
    & $pscp -pw $Password -scp $shPath "root@${OmegaIP}:/tmp/test_flow_manual.sh" 2>&1 | Out-Null
    & $plink -ssh "root@$OmegaIP" -pw $Password -batch "sh /tmp/test_flow_manual.sh" 2>&1
    exit
}

# Fallback: SSH with options for Omega (ssh-rsa)
$scriptContent = Get-Content $shPath -Raw
$sshOpts = @("-o", "HostKeyAlgorithms=+ssh-rsa", "-o", "PubkeyAcceptedAlgorithms=+ssh-rsa", "-o", "StrictHostKeyChecking=accept-new")
$scriptContent | & ssh @sshOpts "root@$OmegaIP" "sh -s" 2>&1

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "SSH failed. Run on Omega: sh /tmp/test_flow_manual.sh" -ForegroundColor Yellow
}
