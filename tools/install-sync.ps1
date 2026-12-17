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
$action = New-ScheduledTaskAction -Execute $bash -WorkingDirectory $root -Argument 'tools/sync.sh scheduled'
Register-ScheduledTask -TaskName $name -Action $action -Trigger @($login, $timer) -Settings $settings -Principal $principal -Force | Out-Null
Start-ScheduledTask -TaskName $name
Get-ScheduledTaskInfo -TaskName $name | Select-Object TaskName, NextRunTime
Write-Host "Scheduled. Latest log: $root\.git\xiaobai-sync.log"
