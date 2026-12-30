@echo off
setlocal
set "RUNTIME=%LOCALAPPDATA%\XandMe\RVC\Applio\env\python.exe"
if not exist "%RUNTIME%" (
 echo Pasang Applio sesuai RVC.md
 exit /b 1
)
"%RUNTIME%" -I "%~dp0xme_rvc.py" %*
