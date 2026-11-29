@echo off
rem Starts the combat arena with enemy waves and every echo. Double-click this file.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\Play.ps1" -Level Graybox %*
if errorlevel 1 pause
