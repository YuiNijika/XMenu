@echo off
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0BuildVI.ps1" %*
exit /b %errorlevel%
