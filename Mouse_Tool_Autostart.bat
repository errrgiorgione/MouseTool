@echo off
setlocal
title Mouse Tool - autostart setup

rem ---- settings: change these only if you rename the program or the task ----
set "TASK_NAME=Mouse Tool"
set "EXE_NAME=Mouse_Tool.exe"

rem ---- administrator rights are needed (the task runs with highest privileges) ----
fltmc >nul 2>&1 && goto :admin
echo Requesting administrator rights...
powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
exit /b

:admin
rem the program is expected in the same folder as this file
set "TOOL_EXE=%~dp0%EXE_NAME%"

echo.
echo   Mouse Tool autostart
echo   Program: %TOOL_EXE%
echo.
choice /c IR /n /m "Press I to install autostart or R to remove it: "
if errorlevel 2 (set "ACTION=remove") else (set "ACTION=install")
echo.

rem run the PowerShell code written at the bottom of this file
powershell -NoProfile -ExecutionPolicy Bypass -Command "$m='###POWERSHELL###'; $t=[IO.File]::ReadAllText('%~f0'); Invoke-Expression $t.Substring($t.LastIndexOf($m)+$m.Length)"
echo.
pause
exit /b

###POWERSHELL###
$ErrorActionPreference = 'Stop'
$taskName = $env:TASK_NAME
$exe      = $env:TOOL_EXE

try {
    if ($env:ACTION -eq 'remove') {
        if (Get-ScheduledTask -TaskName $taskName -ErrorAction SilentlyContinue) {
            Unregister-ScheduledTask -TaskName $taskName -Confirm:$false
            Write-Host "Autostart removed."
        } else {
            Write-Host "Nothing to remove: the task does not exist."
        }
    }
    else {
        if (-not (Test-Path -LiteralPath $exe)) {
            throw "Cannot find $exe. Put this file in the same folder as the program."
        }

        # the user who is running this script (DOMAIN\name, or COMPUTER\name)
        $user = [Security.Principal.WindowsIdentity]::GetCurrent().Name

        # start the program in its own folder, so relative paths keep working
        $action = New-ScheduledTaskAction -Execute $exe -WorkingDirectory (Split-Path -Parent $exe)

        # at every logon of this user
        $trigger = New-ScheduledTaskTrigger -AtLogOn -User $user

        # interactive session (needed for the mouse hook) with highest privileges
        $principal = New-ScheduledTaskPrincipal -UserId $user -LogonType Interactive -RunLevel Highest

        # same settings as the original task
        $settings = New-ScheduledTaskSettingsSet `
            -MultipleInstances IgnoreNew `
            -AllowStartIfOnBatteries `
            -DontStopIfGoingOnBatteries `
            -ExecutionTimeLimit ([TimeSpan]::Zero) `
            -Priority 7

        Register-ScheduledTask -TaskName $taskName -Action $action -Trigger $trigger `
            -Principal $principal -Settings $settings -Force | Out-Null

        Write-Host "Autostart installed for $user."
        Write-Host "The program will start at your next logon."
        Write-Host "To test it now: Task Scheduler > '$taskName' > Run."
    }
}
catch {
    Write-Host "Failed: $($_.Exception.Message)"
}
