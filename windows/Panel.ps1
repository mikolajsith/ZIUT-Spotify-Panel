param([string]$Com,[switch]$TestOnly,[switch]$CheckBuild)
$ErrorActionPreference='Stop'
$root=Join-Path $env:LOCALAPPDATA 'ZIUT\PanelEC11'
[void][IO.Directory]::CreateDirectory($root)
$guard=$null
$owner=$false
if(!$TestOnly -and !$CheckBuild){
 $guard=[System.Threading.Mutex]::new($false,'Local\ZIUT_EC11_v3')
 try{$owner=$guard.WaitOne(0)}catch [Threading.AbandonedMutexException]{$owner=$true}
 if(!$owner){Write-Host 'Panel is already running. Change the port from the green tray icon.';$guard.Dispose();exit 0}
}
try{
Add-Type -AssemblyName System.Runtime.WindowsRuntime
$src=foreach($name in 'PanelPC.cs','Monitor.cs','Tray.cs'){
 [IO.File]::ReadAllText((Join-Path $PSScriptRoot $name))
}
Add-Type -TypeDefinition ($src -join [Environment]::NewLine) -Language CSharp -ReferencedAssemblies 'System.dll','System.Core.dll','System.Drawing.dll','System.Management.dll','System.Windows.Forms.dll','System.Web.dll','System.Web.Extensions.dll'
$managerType=[Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager,Windows.Media.Control,ContentType=WindowsRuntime]
$propertiesType=[Windows.Media.Control.GlobalSystemMediaTransportControlsSessionMediaProperties,Windows.Media.Control,ContentType=WindowsRuntime]
$streamType=[Windows.Storage.Streams.IRandomAccessStreamWithContentType,Windows.Storage.Streams,ContentType=WindowsRuntime]
$adapter=[System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object {
 $_.Name -eq 'AsTask' -and $_.IsGenericMethod -and $_.GetParameters().Count -eq 1 -and $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1'
} | Select-Object -First 1
function Wait-Result($op,[type]$kind){
 $task=$adapter.MakeGenericMethod($kind).Invoke($null,@($op))
 if(!$task.Wait(3500)){throw 'Timeout WinRT'}
 return $task.GetAwaiter().GetResult()
}
function Clean([string]$value){
 $value=$value.Normalize([Text.NormalizationForm]::FormD) -replace '\p{Mn}','' -creplace '\u0142','l' -creplace '\u0141','L' -replace '[^ -~]|\|',' '
 return $value.Substring(0,[Math]::Min(78,$value.Length))
}
function Note([string]$msg){
 [EC11.ECTray]::Log($msg)
 Write-Host $msg
}
function Send-Level([int]$step,[bool]$toggle){
 $frame=[EC11.PanelPC]::Mixer($step,$toggle)
 $port.WriteLine($frame)
}
function Command([string]$cmd){
 if(!$ready){return}
 try{
  if($cmd -eq 'VOL +'){Send-Level 1 $false;return}
  if($cmd -eq 'VOL -'){Send-Level -1 $false;return}
  if($cmd -eq 'MUTE'){Send-Level 0 $true;return}
  if($cmd -eq 'VIEW PC'){
   [EC11.Readings]::Enabled=$true
   $script:nextSensor=0;return
  }
  if($cmd -eq 'VIEW MUSIC' -or $cmd -eq 'BOOT'){
   [EC11.Readings]::Enabled=$false
   $script:refresh=$true;return
  }
  if($session){
   switch($cmd){
    NEXT { $null=Wait-Result ($session.TrySkipNextAsync()) ([bool]) }
    PREV { $null=Wait-Result ($session.TrySkipPreviousAsync()) ([bool]) }
    PLAY_PAUSE { $null=Wait-Result ($session.TryTogglePlayPauseAsync()) ([bool]) }
   }
  }
 }catch{Note "Command $cmd / $($_.Exception.Message)"}
}
function Wait-Ack([string]$ack){
 $timer=[Diagnostics.Stopwatch]::StartNew()
 while($timer.ElapsedMilliseconds -lt 2700){
  if([EC11.ECTray]::Done -or [EC11.ECTray]::Revision -ne $revision){throw 'Settings changed'}
  if(!$port.BytesToRead){Start-Sleep -Milliseconds 5;continue}
  $line=$port.ReadLine().Trim()
  if($line -eq $ack){return}
  if($line -like 'EC11/*'){throw "Detected $line. Upload Panel.ino (EC11/3)."}
  Command $line
 }
 throw "No response $ack"
}
if($CheckBuild){
 [EC11.Readings]::CheckParser()
 if($null -eq $adapter){throw 'WinRT is unavailable'}
 $probe=[EC11.PanelPC]::Mixer(0,$false)
 if($probe -notmatch '^V(-1|[0-9]{1,3})[|][01]$'){throw 'Core Audio error'}
 Write-Host "OK / WinRT, C#, JSON, Core Audio / $probe"
 return
}
if($TestOnly){
 [EC11.Readings]::CheckParser()
 Write-Host 'C# OK. Checking Windows without modifying volume or opening COM.'
 $m=Wait-Result ($managerType::RequestAsync()) $managerType
 $m.GetSessions()|ForEach-Object{Write-Host $_.SourceAppUserModelId}
 Write-Host ([IO.Ports.SerialPort]::GetPortNames() -join ', ')
 Write-Host ([EC11.PanelPC]::Mixer(0,$false))
 Write-Host ([EC11.PanelPC]::LastAudio)
 [EC11.Readings]::Enabled=$true
 [EC11.Readings]::Start()
 Start-Sleep -Seconds 6
 Write-Host 'M CPU_C | GPU_C | FAN_RPM | GPU_RPM | CPU_% | RAM_% | fan identification flag'
 Write-Host ([EC11.Readings]::Packet())
 Write-Host ([EC11.Readings]::Info)
 return
}
[EC11.ECTray]::Launch($Com)
[EC11.Readings]::Start()
Note 'EC11 v3.2. Open settings from the green tray icon.'
$clock=[Diagnostics.Stopwatch]::StartNew()
$lastIssue=''
while(![EC11.ECTray]::Done){
 $revision=[EC11.ECTray]::Revision
 $wanted=[EC11.ECTray]::Port
 $port=$null;$ready=$false;$session=$null;$refresh=$false
 try{
  [EC11.ECTray]::Status='Connecting'
  if([IO.Ports.SerialPort]::GetPortNames() -notcontains $wanted){throw "Port unavailable: $wanted"}
  $manager=Wait-Result ($managerType::RequestAsync()) $managerType
  $port=[IO.Ports.SerialPort]::new($wanted,115200)
  $port.DtrEnable=$true
  $port.ReadTimeout=450
  $port.WriteTimeout=2200
  $port.Open()
  Start-Sleep -Milliseconds 1350
  $port.WriteLine("`n?EC11")
  Wait-Ack 'EC11/3'
  $ready=$true;$lastIssue=''
  [EC11.ECTray]::Status='Connected'
  Note "EC11/3 OK on $wanted"
  $next=0;$nextLevel=0;$nextSensor=0;$last=$null;$lastWarning=''
  while(![EC11.ECTray]::Done -and $revision -eq [EC11.ECTray]::Revision){
   if(!$port.IsOpen){throw 'USB disconnected'}
   while($port.BytesToRead){Command ($port.ReadLine().Trim())}
   $now=$clock.ElapsedMilliseconds
   if($refresh){$last=$null;$next=0;$nextLevel=0;$refresh=$false}
   if($now -ge $nextLevel){
    Send-Level 0 $false
    $nextLevel=$now+850
   }
   if([EC11.Readings]::Enabled -and $now -ge $nextSensor){
    $port.WriteLine([EC11.Readings]::Packet())
    $nextSensor=$now+850
   }
   if($now -lt $next){Start-Sleep -Milliseconds 12;continue}
   $next=$now+900
   try{
    $session=$manager.GetSessions() | Where-Object {$_.SourceAppUserModelId -like '*Spotify*'} | Sort-Object { [int]($_.GetPlaybackInfo().PlaybackStatus.ToString() -eq 'Playing') } -Descending | Select-Object -First 1
    if(!$session){$port.WriteLine('I');$last=$null;continue}
    $p=Wait-Result ($session.TryGetMediaPropertiesAsync()) $propertiesType
   }catch{
    if($port.IsOpen){$manager=Wait-Result ($managerType::RequestAsync()) $managerType;$last=$null;continue}
    throw
   }
   $key="$($p.Title)|$($p.Artist)|$($p.AlbumTitle)"
   $changed=$key -ne $last
   if($changed){$retry=0;$color='646464';$art=$null;$sent=$false}
   if(!$sent -and $clock.ElapsedMilliseconds -ge $retry){
    if(!$art){
     try{
      if(!$p.Thumbnail){throw 'Spotify has not provided artwork to Windows'}
      $raw=Wait-Result ($p.Thumbnail.OpenReadAsync()) $streamType
      $art=[EC11.PanelPC]::ReadCover($raw)
      $color=$art[0]
     }catch{$why=$_.Exception.Message;if($why -ne $lastWarning){Note "Artwork: $why";$lastWarning=$why};$art=$null}
    }
    if($changed -or $art){
     $port.WriteLine("T$color$(Clean $p.Title)|$(Clean $p.Artist)")
     Wait-Ack 'TITLE'
     $last=$key
    }
    if($art){
     for($i=1;$i -le 64;$i++){
      $port.WriteLine($art[$i])
      Start-Sleep -Milliseconds 6
      if($i -lt 64 -and $i%8 -eq 0){Wait-Ack "BLOCK"}
     }
     Wait-Ack 'ART'
     Write-Host "OK  $key  #$color";$lastWarning=''
     $sent=$true
    }
    $retry=$clock.ElapsedMilliseconds+3000
   }
   $play=[int]($session.GetPlaybackInfo().PlaybackStatus.ToString() -eq 'Playing')
   $progress=0
   try{
    $tl=$session.GetTimelineProperties()
    $span=($tl.EndTime-$tl.StartTime).TotalSeconds
    if($span -gt 0){$progress=[int][Math]::Max(0.0,[Math]::Min(1000.0,1000.0*($tl.Position-$tl.StartTime).TotalSeconds/$span))}
   }catch{}
   $port.WriteLine(('S{0}{1:D4}{2}' -f $play,$progress,$color))
  }
 }catch{
  $problem=$_.Exception.Message
  [EC11.ECTray]::Status=$problem
  if($lastIssue -ne $problem){Note "$wanted / $problem";$lastIssue=$problem}
 }finally{
  [EC11.Readings]::Enabled=$false
  if($null -ne $port){try{$port.Dispose()}catch{}}
 }
 for($i=0;$i -lt 20 -and ![EC11.ECTray]::Done -and $revision -eq [EC11.ECTray]::Revision;$i++){Start-Sleep -Milliseconds 100}
}
}catch{
 $detail=$_.Exception.Message+" / "+$_.ScriptStackTrace
 [IO.File]::AppendAllText((Join-Path $root 'start-error.log'),$detail+[Environment]::NewLine)
 throw
}finally{
 if('EC11.Readings' -as [type]){[EC11.Readings]::Stop=$true}
 if('EC11.ECTray' -as [type]){[EC11.ECTray]::Done=$true}
 if($owner){$guard.ReleaseMutex();$guard.Dispose()}
}
