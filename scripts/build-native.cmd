@echo off
setlocal
set "TASK_REPO=%~dp0.."
set "TASK_VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%TASK_VSWHERE%" exit /b 1
for /f "usebackq tokens=*" %%i in (`"%TASK_VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "TASK_VS=%%i"
if not defined TASK_VS exit /b 1
call "%TASK_VS%\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1
if not exist "%TASK_REPO%\.build\native" mkdir "%TASK_REPO%\.build\native"
cd /d "%TASK_REPO%\.build\native"
rc /nologo /fo Version.res "%TASK_REPO%\src\native\Version.rc"
if errorlevel 1 exit /b 1
cl /nologo /LD /O2 /MT /EHsc /W4 /WX /I"%TASK_REPO%\src\native" "%TASK_REPO%\src\native\ThresholdCrawlNative.cpp" Version.res /link /Brepro /OUT:ThresholdCrawlNative.dll
if errorlevel 1 exit /b 1
ml64 /nologo /c "%TASK_REPO%\src\native\NativeProbe.asm"
if errorlevel 1 exit /b 1
cl /nologo /O2 /MT /EHsc /W4 /WX /UNDEBUG /I"%TASK_REPO%\src\native" "%TASK_REPO%\src\native\NativeTests.cpp" NativeProbe.obj /Fe:NativeTests.exe
exit /b %errorlevel%
