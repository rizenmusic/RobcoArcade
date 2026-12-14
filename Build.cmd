@echo off
setlocal
pushd "%~dp0"
set "NVSE_SDK=%~1"
if not defined NVSE_SDK set "NVSE_SDK=%~dp0..\NVSE-6.4.9"
if not exist "%NVSE_SDK%\nvse\nvse\PluginAPI.h" (
    echo Supply the root of the xNVSE 6.4.9 source tree as the first argument.
    exit /b 1
)

if /i not "%VSCMD_ARG_TGT_ARCH%"=="x86" (
    for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "ROBCO_ARCADE_VS=%%i"
    if not defined ROBCO_ARCADE_VS (
        echo Visual Studio with the x86 C++ build tools is required.
        exit /b 1
    )
)
if defined ROBCO_ARCADE_VS call "%ROBCO_ARCADE_VS%\VC\Auxiliary\Build\vcvars32.bat" || exit /b 1

if not exist "build" mkdir "build"
if not exist "build\Data\NVSE\Plugins" mkdir "build\Data\NVSE\Plugins"
cl /nologo /O2 /W4 /EHsc /std:c++20 /MT /LD /DNDEBUG /DWIN32 /DRUNTIME=1 /DRUNTIME_VERSION=0x040020D0 /external:I "%NVSE_SDK%" /external:I "%NVSE_SDK%\nvse" /external:W0 /MP /I . /Fobuild\ /Fe"build\Data\NVSE\Plugins\RobCoArcade.dll" RobCoArcade.cpp src\*.cpp /link user32.lib /INCREMENTAL:NO /IMPLIB:build\RobCoArcade.lib || exit /b 1

copy /y "RobCoArcade.ini" "build\Data\NVSE\Plugins\RobCoArcade.ini" >nul || exit /b 1
if not exist "build\Data\Menus\RobCoArcade" mkdir "build\Data\Menus\RobCoArcade"
copy /y "menus\takeover.xml" "build\Data\Menus\RobCoArcade\takeover.xml" >nul || exit /b 1

cl /nologo /O2 /W4 /WX /EHsc /std:c++17 /MT /F 8388608 /Fo"build\HintRulesTests.obj" /Fe"build\HintRulesTests.exe" HintRulesTests.cpp || exit /b 1
"build\HintRulesTests.exe" || exit /b 1
popd
