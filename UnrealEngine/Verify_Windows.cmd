@echo off
call "%~dp0Tools\Launch.cmd" Verify "%~1"
exit /b %errorlevel%
