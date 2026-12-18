@echo off
REM ----------------------------------------------------------------------------
REM Loads MSVC environment variables, then compiles a release x64 build.
REM ----------------------------------------------------------------------------

setlocal

for /f "usebackq delims=" %%i in (`
	"%programfiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" ^
	-latest ^
	-property installationPath
`) do set VSBUILDROOT=%%i

if not defined VSBUILDROOT (
	echo Visual Studio not found.
	exit /b 1
)

call "%VSBUILDROOT%\VC\Auxiliary\Build\vcvars64.bat"

for %%I in (.) do set "CURDIR=%%~nxI"
msbuild %CURDIR%.vcxproj /p:Configuration=Release /p:Platform=x64
move /Y x64_Release\%CURDIR%.exe .\
rmdir /S /Q x64_Release
pause
