@echo off
REM ----------------------------------------------------------------------------
REM Loads MSVC environment variables, then launches VSCode at current directory.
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
"%localappdata%\Microsoft Visual Studio Code\Code.exe" .
