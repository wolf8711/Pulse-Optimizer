$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '../..')
$exe = (Resolve-Path './build/Pulse64.exe').Path
$data = [IO.File]::ReadAllBytes($exe)
$pe = [BitConverter]::ToInt32($data, 60)
if ([BitConverter]::ToUInt32($data, $pe) -ne 17744 -or
    [BitConverter]::ToUInt16($data, $pe+4) -ne 34404 -or
    [BitConverter]::ToUInt16($data, $pe+24) -ne 523 -or
    [BitConverter]::ToUInt16($data, $pe+92) -ne 2) { throw 'Expected PE32+ x64 GUI' }
$p = Start-Process -FilePath $exe -PassThru
try {
    for ($i=0; $i -lt 100; $i++) {
        Start-Sleep -Milliseconds 100
        $p.Refresh()
        if ($p.HasExited) { throw "Early exit ($($p.ExitCode))" }
        if ($p.MainWindowHandle -ne 0 -and $p.MainWindowTitle -like 'Pulse 64*') { break }
    }
    if ($i -eq 100) { throw 'Main window not found' }
    if (!$p.WaitForInputIdle(5000) -or !$p.Responding) { throw 'Unresponsive UI' }
    if (!$p.CloseMainWindow() -or !$p.WaitForExit(8000)) { throw 'Window did not close' }
    if ($p.ExitCode -ne 0) { throw "Exit code $($p.ExitCode)" }
} finally {
    if (!$p.HasExited) { $p.Kill() }
    $p.Dispose()
}
Write-Output 'PASS Windows GUI open, respond and close'
$null = New-Item -ItemType Directory -Force ./dist
Copy-Item $exe ./dist/Pulse64.exe
Copy-Item ./guide.txt ./dist/START.txt
$hash = (Get-FileHash ./dist/Pulse64.exe -Algorithm SHA256).Hash
"$hash  Pulse64.exe" | Set-Content ./dist/SHA256.txt -Encoding ascii
Write-Output "Pulse64.exe SHA256 $hash"
