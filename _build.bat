@echo off
setlocal
set "vswhere_path=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%vswhere_path%" (
    echo vswhere not found
    exit /b 1
)
for /f "usebackq tokens=*" %%i in (`"%vswhere_path%" -latest -products * -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe`) do (
    set "msbuild_path=%%i"
)
if "%msbuild_path%"=="" (
    echo MSBuild not found
    exit /b 1
)
echo Found MSBuild: %msbuild_path%
"%msbuild_path%" "Dcus External.sln" /t:Rebuild /p:Configuration=Release /p:Platform=x64 /nologo /verbosity:quiet /fileLogger /flp:logfile=_build.log;errorsonly
if %ERRORLEVEL% neq 0 (
    echo BUILD FAILED
    type _build.log
    exit /b 1
)
echo BUILD OK
type _build.log
del _build.log 2>nul
endlocal
