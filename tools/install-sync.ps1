$ErrorActionPreference = 'Stop'
$name = 'XiaobaiFOC-GitHub-Sync'
$root = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
$bash = 'D:\Git_for_windows\bin\bash.exe'
if (!(Test-Path -LiteralPath $bash)) {
    $gitRoot = Split-Path -Parent (Split-Path -Parent (Get-Command git.exe).Source)
    $bash = Join-Path $gitRoot 'bin\bash.exe'
}
if (!(Test-Path -LiteralPath $bash)) { throw 'Git Bash not found' }
if ((git branch --show-current) -ne 'main') { throw 'Switch to main first' }
git rev-parse --verify --quiet refs/xiaobai/last | Out-Null
if ($LASTEXITCODE -ne 0) { throw 'Run tools/sync.sh upload first' }

$user = [Security.Principal.WindowsIdentity]::GetCurrent().Name
$principal = New-ScheduledTaskPrincipal -UserId $user -LogonType Interactive -RunLevel Limited
$login = New-ScheduledTaskTrigger -AtLogOn -User $user
$timer = New-ScheduledTaskTrigger -Once -At (Get-Date).AddMinutes(5) -RepetitionInterval (New-TimeSpan -Minutes 5)
$settings = New-ScheduledTaskSettingsSet -MultipleInstances IgnoreNew -StartWhenAvailable -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit (New-TimeSpan -Minutes 30)
# Run once per trigger, without leaving an interactive shell open.
$command = "& '" + $bash.Replace("'", "''") + "' tools/sync.sh scheduled; exit " + '$LASTEXITCODE'
$arguments = '-NoLogo -NoProfile -NonInteractive -WindowStyle Hidden -Command "' + $command + '"'
$action = New-ScheduledTaskAction -Execute "$PSHOME\powershell.exe" -WorkingDirectory $root -Argument $arguments
Register-ScheduledTask -TaskName $name -Action $action -Trigger @($login, $timer) -Settings $settings -Principal $principal -Force | Out-Null
$log = Join-Path $root '.git\xiaobai-sync.log'
Write-Host "Registered. Latest log: $log"
$previous = (Get-ScheduledTaskInfo -TaskName $name).LastRunTime
Start-ScheduledTask -TaskName $name
Write-Host 'Checking first upload...'
for ($i = 0; $i -lt 90; $i++) {
    Start-Sleep -Seconds 1
    $info = Get-ScheduledTaskInfo -TaskName $name
    if ($info.LastRunTime -eq $previous -or (Get-ScheduledTask -TaskName $name).State -ne 'Ready') { continue }
    if (Test-Path -LiteralPath $log) { Get-Content -LiteralPath $log -Tail 5 }
    if ($info.LastTaskResult -ne 0) { throw "Sync failed ($($info.LastTaskResult)). See $log" }
    Write-Host "Sync succeeded. Next run: $($info.NextRunTime)"
    return
}
throw "Task registered. First run not confirmed within 90 seconds. Check $log"
