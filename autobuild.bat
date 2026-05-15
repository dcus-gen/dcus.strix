@echo off
title DCUS Auto Builder
color 0d

echo =========================================
echo         DCUS Auto Build Script
echo =========================================

:: Create a tools directory if needed
if not exist "build_tools" mkdir build_tools

:: Check for vswhere
set "vswhere_path=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%vswhere_path%" (
    echo [!] vswhere not found in standard location. Downloading...
    curl -sL "https://github.com/microsoft/vswhere/releases/latest/download/vswhere.exe" -o "build_tools\vswhere.exe"
    set "vswhere_path=build_tools\vswhere.exe"
)

echo [*] Finding MSBuild...
for /f "usebackq tokens=*" %%i in (`"%vswhere_path%" -latest -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe`) do (
  set "msbuild_path=%%i"
)

if "%msbuild_path%"=="" (
    echo [!] MSBuild not found! Downloading Visual Studio Build Tools...
    curl -sL "https://aka.ms/vs/17/release/vs_buildtools.exe" -o "build_tools\vs_buildtools.exe"
    echo [*] Installing C++ build tools... This will take a while and may require Administrator privileges.
    start /wait "" "build_tools\vs_buildtools.exe" --quiet --wait --norestart --nocache --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended
    
    echo [*] Finding MSBuild again...
    for /f "usebackq tokens=*" %%i in (`"%vswhere_path%" -latest -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe`) do (
      set "msbuild_path=%%i"
    )
)

if "%msbuild_path%"=="" (
    echo [!] MSBuild still not found! Please install Visual Studio manually.
    pause
    exit /b 1
)

echo [*] MSBuild found at: %msbuild_path%
echo [*] Starting DEBUG build...

"%msbuild_path%" "Dcus External.sln" /p:Configuration=Debug /p:Platform=x64 /t:Rebuild /m

if %ERRORLEVEL% equ 0 (
    echo.
    echo =========================================
    echo [+] Build Successful!
    echo [+] Executable is in the x64\Debug folder.
    echo =========================================
) else (
    echo.
    echo =========================================
    echo [-] Build Failed! Check the errors above.
    echo =========================================
)

pause
