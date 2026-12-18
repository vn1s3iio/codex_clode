@echo off
setlocal
title XiaobaiFOC GitHub Sync
cd /d "D:\codex_clode" || goto fail
if exist "D:\Git_for_windows\cmd\git.exe" set "PATH=D:\Git_for_windows\cmd;%PATH%"
git remote get-url origin | findstr /i /x /l "https://github.com/vn1s3iio/codex_clode.git" >nul || goto fail
git branch --show-current | findstr /x main >nul || goto fail
git diff --quiet || goto dirty
git diff --cached --quiet || goto dirty
git pull --ff-only origin main || goto fail
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "tools\install-sync.ps1" || goto fail
echo You can close this window. Windows will run the task every 5 minutes.
pause
exit /b 0
:dirty
echo Save local changes in D:\codex_clode before updating. Nothing was overwritten.
:fail
echo Setup did not finish or the first sync could not be verified. Check the messages above.
pause
exit /b 1
