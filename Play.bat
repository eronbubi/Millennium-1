@echo off
rem Starts the shrine level (the vertical slice skeleton). Double-click this file.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\Play.ps1" %*
if errorlevel 1 pause
