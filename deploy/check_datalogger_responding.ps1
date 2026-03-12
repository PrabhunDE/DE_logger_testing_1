# Check why the Datalogger (Omega) is not responding when connected to your PC.
# Run from DE-Datalogger folder: .\deploy\check_datalogger_responding.ps1
# Or: .\deploy\check_datalogger_responding.ps1 -OmegaIP "192.168.1.100"
#
# Typical "not responding" causes:
# 1. Wrong IP or different subnet (PC and Omega must be in same network)
# 2. Omega connected by Ethernet to PC but no DHCP - Omega has no IP or different subnet
# 3. DEDatalogger process not running on Omega
# 4. Firewall on PC blocking Omega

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

$sshOpts = @("-o", "HostKeyAlgorithms=+ssh-rsa", "-o", "PubkeyAcceptedAlgorithms=+ssh-rsa")
$plink = $null
foreach ($p in @("$env:ProgramFiles\PuTTY\plink.exe", "plink.exe")) {
    if ($p -and (Test-Path $p)) { $plink = $p; break }
    $found = Get-Command $p -ErrorAction SilentlyContinue
    if ($found) { $plink = $found.Source; break }
}

Write-Host "=== Datalogger not responding? Checking Omega at $OmegaIP ===" -ForegroundColor Cyan
Write-Host ""

# 1. Ping
Write-Host "1. Pinging $OmegaIP ..." -ForegroundColor Yellow
$ping = Test-Connection -ComputerName $OmegaIP -Count 2 -Quiet -ErrorAction SilentlyContinue
if ($ping) {
    Write-Host "   OK - Omega responds to ping. Network path is fine." -ForegroundColor Green
} else {
    Write-Host "   FAIL - No ping reply. Possible causes:" -ForegroundColor Red
    Write-Host "   - Omega is powered off or not connected." -ForegroundColor Gray
    Write-Host "   - Wrong IP. If Omega is on Ethernet to PC, it may use DHCP and get a different IP (e.g. 192.168.1.x)." -ForegroundColor Gray
    Write-Host "   - PC and Omega on different subnets. Set PC IP to same subnet (e.g. 192.168.10.1 if Omega is 192.168.10.10)." -ForegroundColor Gray
    Write-Host "   - Cable unplugged or bad." -ForegroundColor Gray
    Write-Host ""
    Write-Host "   Try: Set your PC Ethernet adapter to 192.168.10.1, subnet 255.255.255.0. Then try 192.168.10.10 or 192.168.3.1 (Omega2 default)." -ForegroundColor White
    exit 1
}

# 2. SSH
Write-Host ""
Write-Host "2. Testing SSH (port 22) ..." -ForegroundColor Yellow
if ($plink) {
    $env:PLINK_PROTOCOL = "ssh"
    & $plink -ssh "root@$OmegaIP" -pw $Password -batch "echo OK" 2>&1 | Out-Null
    if ($LASTEXITCODE -eq 0) {
        Write-Host "   OK - SSH works. You can run: plink -ssh root@$OmegaIP -pw $Password" -ForegroundColor Green
    } else {
        Write-Host "   FAIL - SSH refused or wrong password. Check root password (default admin@123)." -ForegroundColor Red
    }
} else {
    try {
        ssh @sshOpts -o ConnectTimeout=5 -o BatchMode=yes "root@$OmegaIP" "echo OK" 2>&1 | Out-Null
        if ($LASTEXITCODE -eq 0) { Write-Host "   OK - SSH works." -ForegroundColor Green }
        else { Write-Host "   FAIL - SSH failed (wrong key or password)." -ForegroundColor Red }
    } catch {
        Write-Host "   FAIL - SSH failed or ssh not in PATH." -ForegroundColor Red
    }
}

# 3. DEDatalogger process (need SSH)
Write-Host ""
Write-Host "3. Checking if DEDatalogger is running on Omega ..." -ForegroundColor Yellow
if ($plink) {
    $env:PLINK_PROTOCOL = "ssh"
    $proc = & $plink -ssh "root@$OmegaIP" -pw $Password -batch "pidof DEDatalogger" 2>&1
    if ($proc -match "\d+") {
        Write-Host "   OK - DEDatalogger is running (PID $proc)." -ForegroundColor Green
    } else {
        Write-Host "   NOT RUNNING - DEDatalogger is not running. Start it:" -ForegroundColor Red
        Write-Host "   plink -ssh root@$OmegaIP -pw $Password -batch '/etc/init.d/DEDatalogger start'" -ForegroundColor White
    }
} else {
    Write-Host "   (Skipped - need plink or SSH to check)" -ForegroundColor Gray
}

# 4. Web interface (port 80)
Write-Host ""
Write-Host "4. Checking web interface (http://$OmegaIP) ..." -ForegroundColor Yellow
try {
    $r = Invoke-WebRequest -Uri "http://$OmegaIP/" -TimeoutSec 5 -UseBasicParsing -ErrorAction Stop
    Write-Host "   OK - Web UI responded (status $($r.StatusCode)). Open in browser: http://$OmegaIP" -ForegroundColor Green
} catch {
    Write-Host "   FAIL or no reply - Cannot load http://$OmegaIP. Try opening it in a browser." -ForegroundColor Red
    Write-Host "   If Omega is fresh, web server (uhttpd) may need to be enabled on Omega." -ForegroundColor Gray
}

Write-Host ""
Write-Host "=== Summary ===" -ForegroundColor Cyan
Write-Host "If ping OK but browser/SSH fail: check firewall on PC, or try http://$OmegaIP" -ForegroundColor Gray
Write-Host "If nothing works: set PC Ethernet to static IP 192.168.10.1, subnet 255.255.255.0, then try 192.168.10.10" -ForegroundColor Gray
Write-Host "Omega default IP (if not changed) is often 192.168.3.1 (WiFi AP) or DHCP client on Ethernet." -ForegroundColor Gray
