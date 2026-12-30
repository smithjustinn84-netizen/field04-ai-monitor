# Day-to-day helper for the FIELD-04 bridge on Windows.
# Not param(): PowerShell would take "--yes" and "-f" for the names of parameters.
$Do = if ($args.Count) { "$($args[0])" } else { 'status' }; $Opt = "$($args[1])"
if (-not $env:LOCALAPPDATA) { 'This account has no app data folder.'; exit 1 }
$Dest = Join-Path $env:LOCALAPPDATA 'FIELD-04'; $Log = "$Dest\bridge.log"; $RunKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
function Find-Bridge { Get-CimInstance Win32_Process -Filter "Name='pythonw.exe'" | Where-Object { $_.CommandLine -and $_.CommandLine.Contains("$Dest\field04_bridge.py") } }
function Stop-Bridge { Find-Bridge | ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue }; Start-Sleep -Milliseconds 800 }
function Start-Bridge {
  $line = (Get-ItemProperty $RunKey).'FIELD-04'
  if (-not $line) { 'FIELD-04 is not installed.'; exit 1 }
  if (-not (Find-Bridge)) { Invoke-CimMethod -ClassName Win32_Process -MethodName Create -Arguments @{ CommandLine = $line; CurrentDirectory = $Dest } | Out-Null }
}
switch ($Do) {
  'status' { if (Find-Bridge) { 'Bridge: running' } else { 'Bridge: stopped' }; "`nRecent log ($Log):"; Get-Content $Log -Tail 8 -Encoding UTF8 }
  'start' { Start-Bridge; 'Bridge started.' }
  'stop' { Stop-Bridge; 'Bridge stopped.' }
  'restart' { Stop-Bridge; Start-Bridge; 'Bridge restarted.' }
  'logs' { if ($Opt -eq '-f') { Get-Content $Log -Tail 40 -Wait -Encoding UTF8 } else { Get-Content $Log -Tail 40 -Encoding UTF8 } }
  'print' { $env:PYTHONUTF8 = '1'; & @(Get-Item "$Dest\runtime-*\venv\Scripts\python.exe")[0].FullName "$Dest\field04_bridge.py" --print }
  'flash' { "Run 'field04 stop', then open this page in Chrome or Edge, then run 'field04 start':"; '  https://smithjustinn84-netizen.github.io/field04-ai-monitor/' }
  'uninstall' {
    if ($Opt -ne '--yes' -and (Read-Host 'Remove FIELD-04 and its settings from this PC? Type y and press Enter') -notin 'y', 'yes') { 'Nothing was changed.'; exit }
    Stop-Bridge
    Remove-ItemProperty $RunKey 'FIELD-04' -ErrorAction SilentlyContinue
    Remove-Item "$env:USERPROFILE\.local\bin\field04.cmd" -ErrorAction SilentlyContinue
    if (Test-Path "$Dest\.field04-install") {
      Get-ChildItem $Dest -Force -Directory | Where-Object { $_.Name -like 'runtime-*' -or $_.Name -like '.stage-*' -or $_.Name -eq '__pycache__' } | Remove-Item -Recurse -Force
      'field04_bridge.py', 'field04_office.py', 'field04_pc.py', 'field04-board.bin', '.board-update.json', '.office.json', 'config.json', 'bridge.log', 'field04.ps1', '.field04-install' |
        ForEach-Object { Remove-Item -Force "$Dest\$_" -ErrorAction SilentlyContinue }
      if (Get-ChildItem -Force $Dest) { "Left in place, because it holds other files: $Dest" } else { Remove-Item $Dest }
    }
    'FIELD-04 has been removed.'
  }
  default { 'Usage: field04 status | start | stop | restart | logs [-f] | print | flash | uninstall' }
}
