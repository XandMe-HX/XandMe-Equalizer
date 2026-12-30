@echo off
setlocal
set "D=%LOCALAPPDATA%\XandMe\RVC\Studio"
py -3.12 -m venv "%D%\env" || goto fail
"%D%\env\Scripts\python.exe" -m pip install --only-binary=:all: tkinterdnd2 Pillow || goto fail
for %%F in (studio.py xme_rvc.py) do copy /Y "%~dp0%%F" "%D%\" >nul || goto fail
start "" "%D%\env\Scripts\pythonw.exe" "%D%\studio.py"
exit /b 0
:fail
echo Instalasi gagal. Periksa Python 3.12 dan koneksi internet.
pause
exit /b 1
