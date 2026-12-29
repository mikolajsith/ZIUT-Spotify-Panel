param([switch]$Remove)
$ErrorActionPreference='Stop'
$root=Join-Path $env:LOCALAPPDATA 'ZIUT\PanelEC11'
$app=Join-Path $root 'v3'
$shortcut=Join-Path ([Environment]::GetFolderPath('Startup')) 'ZIUT Panel EC11 v3.lnk'
if($Remove){
 if(Test-Path -LiteralPath $shortcut){Remove-Item -LiteralPath $shortcut -Force}
 Write-Host 'Autostart disabled. Exit the running panel using the tray icon.'
 exit 0
}
Write-Host 'Checking syntax and compiling the application...'
$exe=Join-Path $PSHOME 'powershell.exe'
& $exe -NoProfile -MTA -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'Panel.ps1') -CheckBuild
if($LASTEXITCODE -ne 0){throw 'Preflight failed. Autostart was not installed.'}
[void][IO.Directory]::CreateDirectory($app)
foreach($file in 'Panel.ps1','PanelPC.cs','Tray.cs','Monitor.cs','Diagnostics.cmd','Start.cmd','Disable-autostart.cmd','Autostart.ps1'){
 $from=Join-Path $PSScriptRoot $file
 $dest=Join-Path $app $file
 if($from -ne $dest){Copy-Item -LiteralPath $from -Destination $dest -Force}
}
$arguments='-NoLogo -NoProfile -NonInteractive -MTA -WindowStyle Hidden -ExecutionPolicy Bypass -File "'+(Join-Path $app 'Panel.ps1')+'"'
$shell=New-Object -ComObject WScript.Shell
$link=$shell.CreateShortcut($shortcut)
$link.TargetPath=$exe
$link.Arguments=$arguments
$link.WorkingDirectory=$app
$link.Description='ZIUT / Spotify EC11 / notification area icon'
$link.WindowStyle=7
$link.Save()
Start-Process -FilePath $exe -ArgumentList $arguments -WindowStyle Hidden -WorkingDirectory $app
Write-Host 'Added the startup shortcut for the current user.'
Write-Host 'Green tray icon > USB port. Default: COM3.'
Write-Host "Files and logs: $root"
