@echo off
call "%~dp0Tools\Launch.cmd" Build "%~1"
exit /b %errorlevel%
