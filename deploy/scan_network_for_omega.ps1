# Scan the local network for responding hosts (to find Omega or other devices).
# Run this on your PC (same network as the Omega). No router login needed.
#
# Usage:
#   .\scan_network_for_omega.ps1
#   .\scan_network_for_omega.ps1 -Subnet "192.168.10"
#   .\scan_network_for_omega.ps1 -Subnet "192.168.3"
#
# Then try opening http://<IP> in browser for each responding host; Omega may be one of them.

param(
    [string]$Subnet = "192.168.10"
)

Write-Host "Scanning $Subnet.1 - $Subnet.254 for responding hosts..." -ForegroundColor Cyan
Write-Host "(This may take 1-2 minutes. Run on your PC when connected to the same network as Omega.)" -ForegroundColor Gray
Write-Host ""

$found = @()
1..254 | ForEach-Object {
    $ip = "$Subnet.$_"
    $result = $null
    try {
        $result = Test-Connection -ComputerName $ip -Count 1 -Quiet -ErrorAction SilentlyContinue
    } catch {}
    if ($result) {
        $found += $ip
        Write-Host "  $ip responds" -ForegroundColor Green
    }
}

Write-Host ""
if ($found.Count -eq 0) {
    Write-Host "No hosts responded on $Subnet.x. Check cable, power, and that PC is on the same subnet." -ForegroundColor Yellow
    Write-Host "Try: .\scan_network_for_omega.ps1 -Subnet `"192.168.3`" (Omega2 default AP subnet)" -ForegroundColor Gray
} else {
    Write-Host "Found $($found.Count) host(s). Try in browser: http://<IP> (e.g. http://$($found[0]))" -ForegroundColor Green
    Write-Host "Omega is often at .10 or .1 (e.g. $Subnet.10 or $Subnet.1)." -ForegroundColor Gray
}
