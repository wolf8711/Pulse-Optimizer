@echo off
setlocal
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" exit /b 1
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
if not defined VSROOT exit /b 1
call "%VSROOT%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 || exit /b 1
set "PATH=%ProgramFiles%\LLVM\bin;%PATH%"
where clang-cl.exe || exit /b 1
if not exist build mkdir build
cd build || exit /b 1
python ..\src\prepare.py || exit /b 1
rc.exe /nologo /fo app.res app.rc || exit /b 1
set "CC=clang-cl.exe /nologo /TC /O2 /MT /utf-8 /clang:-std=gnu17 /I. /W3"
set "LIBS=kernel32.lib user32.lib gdi32.lib shell32.lib ole32.lib dwmapi.lib powrprof.lib advapi32.lib comdlg32.lib d3d11.lib d3dcompiler.lib runtimeobject.lib winmm.lib"
%CC% ..\src\windows.c app.res /Fe:Pulse64.exe /link /manifest:no /subsystem:windows /machine:x64 /dynamicbase /nxcompat /highentropyva %LIBS% || exit /b 1
%CC% ..\src\tests\native.c /Fe:NativeTests.exe /link /subsystem:console /machine:x64 %LIBS% || exit /b 1
NativeTests.exe || exit /b 1
echo Windows native tests passed.
