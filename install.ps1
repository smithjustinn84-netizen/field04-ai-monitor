# Downloads the latest FIELD-04 installer for Windows and runs it. In PowerShell:
#   irm https://raw.githubusercontent.com/smithjustinn84-netizen/field04-ai-monitor/main/install.ps1 | iex
# It needs no administrator rights. The download is deleted afterwards.
& {
  $ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'
  [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
  $work = Join-Path ([IO.Path]::GetTempPath()) ('field04-' + [Guid]::NewGuid())
  New-Item -ItemType Directory $work | Out-Null
  try {
    Write-Host 'Downloading the FIELD-04 installer...'
    try { Invoke-WebRequest -UseBasicParsing 'https://github.com/smithjustinn84-netizen/field04-ai-monitor/releases/latest/download/FIELD-04-Windows.zip' -OutFile "$work\f.zip" }
    catch { Write-Host "The download didn't work. Check the internet connection. If that's fine, the latest release may not support Windows yet."; return }
    Expand-Archive "$work\f.zip" $work
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$work\FIELD-04\install.ps1"
  } finally { Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue }
}
