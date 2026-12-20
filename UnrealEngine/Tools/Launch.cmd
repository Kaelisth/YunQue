@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "YQ_MODE=%~1"
for %%D in ("%~dp0..") do set "YQ_DIR=%%~fD"
set "YQ_PROJECT=%YQ_DIR%\YunQue.uproject"
set "YQ_MAP=/Game/YunQue/Maps/L_Promenade"
set "YQ_LEVEL=%YQ_DIR%\Content\YunQue\Maps\L_Promenade.umap"
set "YQ_MODULE=%YQ_DIR%\Binaries\Win64\UnrealEditor-YunQue.dll"
set "YQ_LIST=%YQ_DIR%\Saved\YunQue_Packages.txt"
set "YQ_MARK=%YQ_DIR%\Saved\YunQue_Ready.txt"
set "YQ_TEST=%YQ_DIR%\Saved\YunQue_Runtime.txt"
set "YQ_UE=%~2"
if not defined YQ_UE if defined UE_ROOT set "YQ_UE=%UE_ROOT%"
if not defined YQ_UE if defined UE_EDITOR for %%D in ("%UE_EDITOR%\..\..\..\..") do set "YQ_UE=%%~fD"
if not defined YQ_UE if exist "%ProgramFiles%\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" set "YQ_UE=%ProgramFiles%\Epic Games\UE_5.9"
if not defined YQ_UE for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\5.9" /v InstalledDirectory 2^>nul') do if /I "%%A"=="REG_SZ" set "YQ_UE=%%B"
if not defined YQ_UE goto EngineMissing
set "YQ_EDITOR=%YQ_UE%\Engine\Binaries\Win64\UnrealEditor.exe"
set "YQ_BUILD=%YQ_UE%\Engine\Build\BatchFiles\Build.bat"
if not exist "%YQ_EDITOR%" goto EngineMissing
if not exist "%YQ_BUILD%" goto EngineMissing
for %%F in ("%YQ_PROJECT%" "%YQ_DIR%\Tools\Build.py" "%YQ_DIR%\SourceArt\Meshes\SK_Xuanyi.fbx" "%YQ_DIR%\Content\YunQueMotion\Chizun.yqm") do (
    if not exist "%%~fF" goto Incomplete
    if "%%~zF"=="0" goto Incomplete
)
if /I "%YQ_MODE%"=="Verify" goto Compile
if /I "%YQ_MODE%"=="Build" goto Compile
if /I not "%YQ_MODE%"=="Play" goto Failure
call :HaveFiles
if not errorlevel 1 goto Play

:Compile
rem Invalidate the previous result before invoking the compiler.
if exist "%YQ_MARK%" del /q "%YQ_MARK%"
if exist "%YQ_MARK%" goto ImportError
if /I "%YQ_MODE%"=="Verify" if exist "%YQ_TEST%" del /q "%YQ_TEST%"
if /I "%YQ_MODE%"=="Verify" if exist "%YQ_TEST%" goto TestError
echo.
echo [1/3] Building YunQueEditor for Unreal Engine 5.9. Close other copies of this project first.
call "%YQ_BUILD%" YunQueEditor Win64 Development -Project="%YQ_PROJECT%" -WaitMutex -NoHotReloadFromIDE
if errorlevel 1 goto BuildError
echo.
echo [2/3] Importing the source art and checking the level. The first shader build takes time.
set "YQ_VERIFY="
if /I "%YQ_MODE%"=="Verify" set "YQ_VERIFY=-YunQueVerifyMaterials"
start "YunQue Import" /wait "%YQ_EDITOR%" "%YQ_PROJECT%" /Engine/Maps/Entry -ExecutePythonScript="%YQ_DIR%\Tools\Build.py" %YQ_VERIFY% -NoSplash -Unattended -NoSound -NoP4 -log
if errorlevel 1 goto ImportError
call :HaveFiles
if errorlevel 1 goto ImportError
if /I "%YQ_MODE%"=="Verify" goto Verify
if /I "%YQ_MODE%"=="Play" goto Play
echo [3/3] Opening the editable level. Press Play, then click the viewport.
start "YunQue Editor" "%YQ_EDITOR%" "%YQ_PROJECT%" %YQ_MAP% -NoSplash
exit /b %errorlevel%

:Play
echo [3/3] Starting YunQue. WASD / Mouse / Shift / V / Mouse wheel / Esc
start "YunQue" "%YQ_EDITOR%" "%YQ_PROJECT%" %YQ_MAP% -game -NoSplash
exit /b %errorlevel%

:Verify
echo [3/3] Running the 830-frame in-engine test.
start "YunQue Verify" /wait "%YQ_EDITOR%" "%YQ_PROJECT%" %YQ_MAP% -game -YunQueSelfTest -Unattended -NoSplash -NoSound -NoP4 -log
if errorlevel 1 goto TestError
if not exist "%YQ_TEST%" goto TestError
set "YQ_STATUS="
rem Read the final digit even if the UTF-8 report has no trailing CRLF.
for /f "usebackq delims=" %%Q in ("%YQ_TEST%") do (
    if defined YQ_STATUS goto TestError
    set "YQ_STATUS=%%Q"
)
setlocal EnableDelayedExpansion
if not "!YQ_STATUS:~0,38!"=="PASS | frames 830 | failures 0 | bind " (
    endlocal
    goto TestError
)
if not "!YQ_STATUS:~-15!"==" | queries 2985" (
    endlocal
    goto TestError
)
endlocal
type "%YQ_TEST%"
echo.
if not defined YQ_BATCH pause
exit /b 0

:HaveFiles
setlocal EnableExtensions DisableDelayedExpansion
for %%F in ("%YQ_MODULE%" "%YQ_MARK%" "%YQ_LEVEL%" "%YQ_LIST%") do (
    if not exist "%%~fF" exit /b 1
    if "%%~zF"=="0" exit /b 1
)
set "YQ_TAG="
set /p "YQ_TAG=" <"%YQ_MARK%"
setlocal EnableDelayedExpansion
if not "!YQ_TAG!"=="YunQue-Explore-2.0.1-Ready" exit /b 1
endlocal
set /a YQ_CHECKED=0 >nul
for /f "usebackq delims=" %%P in ("%YQ_LIST%") do (
    if defined YQ_PKG_%%P exit /b 1
    set "YQ_PKG_%%P=1"
    if not exist "%YQ_DIR%\Content\%%P" exit /b 1
    for %%F in ("%YQ_DIR%\Content\%%P") do if "%%~zF"=="0" exit /b 1
    set /a YQ_CHECKED+=1 >nul
)
if not "%YQ_CHECKED%"=="171" exit /b 1
if not defined YQ_PKG_YunQue/Maps/L_Promenade.umap exit /b 1
exit /b 0

:EngineMissing
echo Unreal Engine 5.9 not found. Use the engine folder, for example
echo Play_Windows.cmd "D:\Epic Games\UE_5.9"
echo Or set UE_ROOT to the directory containing Engine.
goto Failure
:Incomplete
echo Extract the entire YunQue folder before opening this file.
goto Failure
:BuildError
echo C++ build failed. Check the toolchain used by UE 5.9, the Windows SDK and the output above.
goto Failure
:ImportError
if exist "%YQ_MARK%" del /q "%YQ_MARK%"
echo Editor generation failed. Check Saved\YunQue_Build.json and Saved\Logs\YunQue.log
goto Failure
:TestError
if exist "%YQ_MARK%" del /q "%YQ_MARK%"
echo Native test did not pass. Check Saved\YunQue_Runtime.txt and Saved\Logs\YunQue.log
if exist "%YQ_TEST%" type "%YQ_TEST%"
:Failure
echo.
if not defined YQ_BATCH pause
exit /b 1
