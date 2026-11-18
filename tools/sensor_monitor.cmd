@echo off
rem Live sensor monitor: prints one fresh line of 29 sensor values per second from COM4.
rem Port as in the data interface spec: 1M 8N1, no flow control, ASCII lines with CRLF.
rem Lines starting with '#' are diagnostics and are skipped.
rem Usage: sensor_monitor.cmd [COMport]   (default COM4). Stop with Ctrl+C.
set PORT=%1
if "%PORT%"=="" set PORT=COM4
powershell -NoProfile -ExecutionPolicy Bypass -Command ^
  "$port = New-Object System.IO.Ports.SerialPort '%PORT%',1000000,'None',8,'One';" ^
  "$port.Handshake = 'None'; $port.NewLine = [Environment]::NewLine; $port.ReadTimeout = 2000; $port.DtrEnable = $true;" ^
  "try { $port.Open() } catch { Write-Host ('Cannot open %PORT% - is PuTTY or another monitor using it? (' + $_.Exception.Message + ')'); exit 1 };" ^
  "try { while ($true) {" ^
  "  $port.DiscardInBuffer(); $null = $port.ReadLine();" ^
  "  do { $line = $port.ReadLine().Trim() } while ($line.StartsWith('#'));" ^
  "  Write-Host ('[{0:HH:mm:ss}] {1}' -f (Get-Date), $line);" ^
  "  Start-Sleep -Milliseconds 1000 } }" ^
  "catch [TimeoutException] { Write-Host 'No data received (timeout).' }" ^
  "finally { $port.Close() }"
