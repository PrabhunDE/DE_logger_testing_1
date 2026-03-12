# Run manual MQTT/config check on Omega via SSH.
# Usage: .\check_mqtt_manual.ps1
#        .\check_mqtt_manual.ps1 -OmegaIP "192.168.1.100"
# If Omega is not reachable, run the check_mqtt_manual.sh script on the Omega itself.

param(
    [string]$OmegaIP = "192.168.10.10"
)

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$hostFile = Join-Path $ScriptDir "omega_host.txt"
if (Test-Path $hostFile) {
    $first = (Get-Content $hostFile -First 1).Trim()
    if ($first -and $first -notmatch "^\s*#") { $OmegaIP = $first }
}

Write-Host "=== Manual check on Omega ($OmegaIP) ===" -ForegroundColor Cyan
Write-Host ""

$shPath = Join-Path $ScriptDir "check_mqtt_manual.sh"
$runScript = Test-Path $shPath

# Run the shell script on Omega via SSH (script is sent via stdin)
if ($runScript) {
    $scriptContent = Get-Content $shPath -Raw
    $scriptContent | ssh "root@$OmegaIP" "sh -s" 2>&1
    if ($LASTEXITCODE -ne 0) {
        Write-Host "SSH failed. If you use password auth, run the check on Omega directly:" -ForegroundColor Yellow
        Write-Host "  1. Copy deploy/check_mqtt_manual.sh to Omega (e.g. scp or paste)." -ForegroundColor Gray
        Write-Host "  2. On Omega: sh check_mqtt_manual.sh" -ForegroundColor Gray
    }
} else {
    # Fallback: simple commands
    ssh "root@$OmegaIP" "cat /etc/Datalogger/settings/mqtt.conf 2>/dev/null || echo 'mqtt.conf not found'; echo '---'; ps | grep DEDatalogger; echo '---'; logread | grep -i mqtt | tail -10" 2>&1
}

Write-Host ""
Write-Host "To run DEDatalogger manually in foreground (see MQTT logs live):" -ForegroundColor Yellow
Write-Host "  ssh root@$OmegaIP" -ForegroundColor Gray
Write-Host "  /etc/init.d/DEDatalogger stop; killall DEDatalogger 2>/dev/null; /usr/bin/DEDatalogger" -ForegroundColor Gray
Write-Host "  (Ctrl+C to stop, then: /etc/init.d/DEDatalogger start)" -ForegroundColor Gray
