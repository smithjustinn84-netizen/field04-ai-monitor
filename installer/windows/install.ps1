# Installs (or updates) the FIELD-04 bridge on Windows for the signed-in user, and starts it at sign-in.
# Everything goes in %LOCALAPPDATA%\FIELD-04, plus one sign-in entry and the "field04" command. No administrator rights.
$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
$UvVersion = '0.14.0'   # downloads Python and the parts; removed again afterwards
$UvSha = @{ x86_64 = '4599e5fcab7f4eb1c1524c2ead0a95f825971b5d32015cdc22477193b4b7e27f'; aarch64 = '8499027486706f43a068b484e8ff22cc2eafe84d9207da46de848832544ff404' }
$PyVersion = '3.13.18'
$Files = 'field04_bridge.py', 'field04_office.py', 'field04_pc.py', 'field04-board.bin'
if (-not $env:LOCALAPPDATA) { Write-Host 'FIELD-04 was not installed: this account has no app data folder.'; exit 1 }
$Src = Join-Path $PSScriptRoot 'files'; $Dest = Join-Path $env:LOCALAPPDATA 'FIELD-04'; $Log = Join-Path $Dest 'bridge.log'
$RunKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'

function Fail($why) {
  Write-Host "`nFIELD-04 was not installed: $why"
  foreach ($d in $Stage, $newRt) { if ($d) { Remove-Item -Recurse -Force $d -ErrorAction SilentlyContinue } }
  exit 1
}
function Call { # runs a program and fails if it does; its messages are only shown then
  $exe, $rest = $args
  $ErrorActionPreference = 'Continue'
  $said = & $exe @rest 2>&1 | Out-String
  if ($LASTEXITCODE) { Fail "a step didn't work: $said" }
}
function Stop-Bridge {
  Get-CimInstance Win32_Process -Filter "Name='pythonw.exe'" | Where-Object { $_.CommandLine -and $_.CommandLine.Contains("$Dest\field04_bridge.py") } |
    ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue }
  Start-Sleep -Milliseconds 800
}
function Start-Bridge($line) { # as a separate program, so it stays when this window closes
  Invoke-CimMethod -ClassName Win32_Process -MethodName Create -Arguments @{ CommandLine = $line; CurrentDirectory = $Dest } | Out-Null
}
function Read-Log { # the bridge keeps this file open
  if (-not (Test-Path $Log)) { return '' }
  $f = [IO.File]::Open($Log, 'Open', 'Read', 'ReadWrite')
  try { return (New-Object IO.StreamReader($f)).ReadToEnd() } finally { $f.Dispose() }
}
function New-Log($from) { $all = Read-Log; if ($all.Length -lt $from) { $all } else { $all.Substring($from) } }  # it starts afresh when it gets long
function Wait-Bridge($from) { # connected, waiting, or nothing if it didn't start
  foreach ($i in 1..100) {
    Start-Sleep -Milliseconds 200
    $new = New-Log $from
    if ($new.Contains('connected on')) { return 'connected' }
    if ($new.Contains('waiting for the board') -or $new.Contains('link lost') -or $new.Contains("isn't allowed")) { return 'waiting' }
  }
}

Write-Host "FIELD-04 installer`n"
if ((Test-Path $Dest) -and -not (Test-Path "$Dest\.field04-install") -and (Get-ChildItem -Force $Dest)) { Fail "the folder $Dest already exists and wasn't made by this installer." }
New-Item -ItemType Directory -Force $Dest | Out-Null; Set-Content "$Dest\.field04-install" ''
$Stage = Join-Path $Dest ('.stage-' + [Guid]::NewGuid()); New-Item -ItemType Directory "$Stage\old" | Out-Null

# Reuse the Python that's already installed when it's the right one.
$arch = if ($env:PROCESSOR_ARCHITECTURE -eq 'ARM64') { 'aarch64' } else { 'x86_64' }
$id = "$arch $PyVersion " + (Get-FileHash "$Src\requirements.txt").Hash
$rt = Get-ChildItem $Dest -Directory -Filter 'runtime-*' | Where-Object { (Get-Content "$($_.FullName)\id" -ErrorAction SilentlyContinue) -eq $id } | Select-Object -Last 1 -ExpandProperty FullName
if ($rt) { Write-Host 'Updating the bridge...' } else {
  Write-Host 'Downloading Python and the other parts for this PC...'
  try { Invoke-WebRequest -UseBasicParsing "https://github.com/astral-sh/uv/releases/download/$UvVersion/uv-$arch-pc-windows-msvc.zip" -OutFile "$Stage\uv.zip" }
  catch { Fail "the download didn't work. Check the internet connection, then run this again." }
  if ((Get-FileHash "$Stage\uv.zip").Hash -ne $UvSha[$arch]) { Fail "a downloaded file didn't match its expected checksum, so it was not used." }
  Expand-Archive "$Stage\uv.zip" "$Stage\uv"
  $uv = Get-ChildItem -Recurse "$Stage\uv" -Filter uv.exe | Select-Object -First 1 -ExpandProperty FullName
  # Ignore any uv settings already on this PC, and keep everything inside our own folder.
  Get-ChildItem env: | Where-Object { $_.Name -like 'UV_*' } | ForEach-Object { Remove-Item "env:$($_.Name)" }
  $rt = Join-Path $Dest ('runtime-' + (Get-Date -Format yyyyMMddHHmmss)); $newRt = $rt
  $env:UV_NO_CONFIG = '1'; $env:UV_MANAGED_PYTHON = '1'; $env:UV_CACHE_DIR = "$Stage\cache"; $env:UV_PYTHON_INSTALL_DIR = "$rt\python"
  Call $uv python install -q --no-bin --no-registry $PyVersion
  Call $uv venv -q --no-project --python $PyVersion "$rt\venv"
  Call $uv pip install -q --python "$rt\venv\Scripts\python.exe" --require-hashes --only-binary :all: -r "$Src\requirements.txt"
  Set-Content "$rt\id" $id
}
# Loads the bridge the way it will run, without contacting the board or any AI tool.
Push-Location $Src
Call "$rt\venv\Scripts\python.exe" -B -c 'import field04_bridge as b; b.pc.computer().controls(); b.find_port()'
Pop-Location

# Switch over. Up to here, an existing install hasn't been touched and is still running.
Stop-Bridge
$oldLine = (Get-ItemProperty $RunKey -ErrorAction SilentlyContinue).'FIELD-04'
foreach ($f in $Files) { if (Test-Path "$Dest\$f") { Move-Item "$Dest\$f" "$Stage\old\$f" }; if (Test-Path "$Src\$f") { Copy-Item "$Src\$f" "$Dest\$f" } }
$kept = Test-Path "$Dest\config.json"; if (-not $kept) { Copy-Item "$Src\config.json" "$Dest\config.json" }
$line = "`"$rt\venv\Scripts\pythonw.exe`" `"$Dest\field04_bridge.py`" --log `"$Log`""
if (-not (Test-Path $RunKey)) { New-Item $RunKey | Out-Null }
$from = (Read-Log).Length
Start-Bridge $line
$result = Wait-Bridge $from
if (-not $result) {
  $why = New-Log $from; Stop-Bridge
  foreach ($f in $Files) { Remove-Item "$Dest\$f" -ErrorAction SilentlyContinue; if (Test-Path "$Stage\old\$f") { Move-Item "$Stage\old\$f" "$Dest\$f" } }
  if ($oldLine) { Start-Bridge $oldLine; Fail "the new version didn't start, so the previous one was put back.`n$why" }
  Fail "the bridge didn't start.`n$why"
}
$newRt = $null
Set-ItemProperty $RunKey 'FIELD-04' $line
Copy-Item "$PSScriptRoot\field04.ps1" "$Dest\field04.ps1"
$bin = Join-Path $env:USERPROFILE '.local\bin'; New-Item -ItemType Directory -Force $bin | Out-Null
# "(goto)" ends the batch file first, so that uninstalling can remove it without a complaint from Windows
Set-Content "$bin\field04.cmd" "@(goto) 2>nul & powershell.exe -NoProfile -ExecutionPolicy Bypass -File `"%LOCALAPPDATA%\FIELD-04\field04.ps1`" %*" -Encoding Ascii
Get-ChildItem $Dest -Directory -Filter 'runtime-*' | Where-Object { $_.FullName -ne $rt } | Remove-Item -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item -Recurse -Force $Stage -ErrorAction SilentlyContinue

Write-Host "`nFIELD-04 is installed and starts by itself when you sign in."
Write-Host $(if ($result -eq 'connected') { '  Board: connected' } else { '  Board: not connected yet. Plug it in by USB' })
if ($kept) { Write-Host '  Your existing config.json was kept' }
Write-Host "  Commands: $bin\field04 status | logs | restart | print | uninstall"
