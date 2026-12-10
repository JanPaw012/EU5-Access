# Read-only system evidence for the two reported loading crashes. No launch,
# process termination, configuration, private text or window/command contents.
param([switch]$CurrentOnly)
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$taskBin='C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries'
$taskManifest=Get-Content -LiteralPath (Join-Path $taskRoot 'build\inprocess-install.json') -Raw | ConvertFrom-Json
$taskExeHash='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
if($taskManifest.Mode -ne 'Active' -or $taskManifest.ExeHash -ne $taskExeHash -or
 (Get-FileHash -LiteralPath (Join-Path $taskBin 'eu5.exe') -Algorithm SHA256).Hash -ne $taskExeHash){throw 'EXE_OR_MANIFEST_CHANGED'}
$taskFiles=@{Core='EU5AccessCore.dll';Proxy='VERSION.dll';Controller='nvdaControllerClient.dll';License='EU5Access-NVDA-license.txt'}
if(@($taskManifest.Files.PSObject.Properties).Count -ne 4){throw 'MANIFEST_COUNT'}
foreach($taskName in $taskFiles.Keys){
 if((Get-FileHash -LiteralPath (Join-Path $taskBin $taskFiles[$taskName]) -Algorithm SHA256).Hash -ne $taskManifest.Files.$taskName){throw 'OWN_FILE_CHANGED'}
}
'CRASH_CURRENT_CORE='+$taskManifest.Files.Core
$taskGames=@(Get-Process eu5 -ErrorAction SilentlyContinue)
'CRASH_CURRENT_EU5_COUNT='+$taskGames.Count
foreach($taskGame in $taskGames){
 if($taskGame.MainModule.FileName -ne (Join-Path $taskBin 'eu5.exe')){throw 'EU5_PATH'}
 'CRASH_CURRENT_EU5 pid='+$taskGame.Id+' creation='+$taskGame.StartTime.ToFileTimeUtc()
}
$taskOs=Get-CimInstance Win32_OperatingSystem
'CURRENT_MEMORY_NOT_CRASH_SAMPLE physical_kib='+$taskOs.TotalVisibleMemorySize+' free_kib='+$taskOs.FreePhysicalMemory+' virtual_kib='+$taskOs.TotalVirtualMemorySize+' free_virtual_kib='+$taskOs.FreeVirtualMemory
if($CurrentOnly){
 Get-Process -Name 'SteelSeries*' -ErrorAction SilentlyContinue |
  Sort-Object ProcessName,Id |
  ForEach-Object {'CURRENT_STEELSERIES name='+$_.ProcessName+' pid='+$_.Id+' private_bytes='+$_.PrivateMemorySize64+' working_set_bytes='+$_.WorkingSet64}
 'CRASH_CURRENT_END payloads=0 game_calls=0'
 return
}
$taskFrom=[DateTimeOffset]::Parse('2026-10-15T19:50:00Z').LocalDateTime
$taskTo=[DateTimeOffset]::Parse('2026-10-15T20:00:00Z').LocalDateTime
$taskResource=@(Get-WinEvent -FilterHashtable @{LogName='System';ProviderName='Microsoft-Windows-Resource-Exhaustion-Detector';Id=2004;StartTime=$taskFrom;EndTime=$taskTo} -MaxEvents 16 -ErrorAction SilentlyContinue)
'CRASH_RESOURCE_EVENT_COUNT='+$taskResource.Count
foreach($taskEvent in $taskResource){
 'RESOURCE_EVENT utc='+$taskEvent.TimeCreated.ToUniversalTime().ToString('o')
 [xml]$taskXml=$taskEvent.ToXml()
 foreach($taskField in @('SystemCommitLimit','SystemCommitCharge','ProcessCommitCharge','PhysicalMemorySize','PhysicalMemoryUsage')){
  foreach($taskNode in @($taskXml.SelectNodes('//*[local-name()="'+$taskField+'"]'))){
   if($taskNode.InnerText -match '^\d{1,20}$'){'RESOURCE_VALUE '+$taskField+'='+$taskNode.InnerText}
  }
 }
 foreach($taskCharge in @($taskXml.SelectNodes('//*[local-name()="CommitCharge"]')) | Select-Object -First 8){
  $taskParent=$taskCharge.ParentNode
  $taskProcessName=$taskParent.SelectSingleNode('*[local-name()="Name"]')
  $taskProcessId=$taskParent.SelectSingleNode('*[local-name()="ID"]')
  if($taskProcessName -and $taskProcessName.InnerText -match '^[A-Za-z0-9_.-]{1,80}$' -and $taskCharge.InnerText -match '^\d{1,20}$'){
   'RESOURCE_PROCESS name='+$taskProcessName.InnerText+' commit_bytes='+$taskCharge.InnerText
   if($taskProcessId -and $taskProcessId.InnerText -match '^\d{1,10}$'){'RESOURCE_PROCESS_ID='+$taskProcessId.InnerText}
  }
 }
}
$taskApplication=@(Get-WinEvent -FilterHashtable @{LogName='Application';Id=1000;StartTime=$taskFrom;EndTime=$taskTo} -MaxEvents 32 -ErrorAction SilentlyContinue)
$taskMatches=0
foreach($taskEvent in $taskApplication){
 [xml]$taskXml=$taskEvent.ToXml()
 $taskFields=@{}
 foreach($taskNode in $taskXml.Event.EventData.Data){$taskFields[[string]$taskNode.Name]=[string]$taskNode.'#text'}
 if($taskFields['AppName'] -ne 'eu5.exe'){continue}
 $taskMatches++
 'APPLICATION_EVENT utc='+$taskEvent.TimeCreated.ToUniversalTime().ToString('o')
 foreach($taskField in @('ExceptionCode','FaultingOffset','ProcessId')){
  if($taskFields[$taskField] -match '^(0x)?[0-9a-fA-F]{1,16}$'){'APPLICATION_VALUE '+$taskField+'='+$taskFields[$taskField]}
 }
 if($taskFields['ModuleName'] -in @('eu5.exe','EU5AccessCore.dll','VERSION.dll','KERNELBASE.dll','ntdll.dll')){'APPLICATION_MODULE='+$taskFields['ModuleName']}
}
'CRASH_APPLICATION_EVENT_COUNT='+$taskMatches
Get-Process | Where-Object {$_.PrivateMemorySize64 -gt 2147483648} |
 Sort-Object PrivateMemorySize64 -Descending | Select-Object -First 8 |
 ForEach-Object {if($_.ProcessName -match '^[A-Za-z0-9_.-]{1,80}$'){'CURRENT_LARGE_PROCESS name='+$_.ProcessName+' pid='+$_.Id+' private_bytes='+$_.PrivateMemorySize64+' working_set_bytes='+$_.WorkingSet64}}
Get-ChildItem -LiteralPath (Join-Path $env:LOCALAPPDATA 'EU5Access') -File |
 Where-Object {$_.LastWriteTimeUtc -ge [DateTime]'2026-10-15T19:45:00Z' -and $_.Name -match '^[a-zA-Z0-9_.-]+$'} |
 ForEach-Object {'OWN_LOG_FILE name='+$_.Name+' bytes='+$_.Length+' utc='+$_.LastWriteTimeUtc.ToString('o')}
'CRASH_SYSTEM_END payloads=0 game_calls=0'
