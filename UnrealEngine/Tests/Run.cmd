@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0.."
if errorlevel 1 exit /b 1
where cl.exe >nul 2>&1
if errorlevel 1 goto NeedCL
if not exist "Saved\Tests" mkdir "Saved\Tests"
for %%N in (Movement Footwork Boundary Camera Court Attention) do (
    echo.
    echo -- %%N --
    cl.exe /nologo /std:c++20 /O2 /EHsc /permissive- /W4 /utf-8 /Fo"Saved\Tests\%%N.obj" /Fe"Saved\Tests\%%N.exe" "Tests\%%N.cpp"
    if errorlevel 1 goto Failed
    "Saved\Tests\%%N.exe" >"Saved\Tests\%%N.txt" 2>&1
    if errorlevel 1 (
        type "Saved\Tests\%%N.txt"
        goto Failed
    )
    type "Saved\Tests\%%N.txt"
)
echo All six portable suites passed. These checks do not start Unreal Engine.
popd
exit /b 0

:NeedCL
echo Open the Visual Studio x64 Native Tools Command Prompt and run Tests\Run.cmd
:Failed
popd
exit /b 1
