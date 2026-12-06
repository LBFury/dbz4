@echo off
rem pkg-config for the Steam Runtime sysroot. Needs Python 3: RB1_PYTHON, python.exe or py.exe in PATH.
if defined RB1_PYTHON ( "%RB1_PYTHON%" -I "%~dp0pkgconf.py" %* & exit /b )
for %%P in (python.exe) do if not "%%~$PATH:P"=="" ( "%%~$PATH:P" -I "%~dp0pkgconf.py" %* & exit /b )
py.exe -3 -I "%~dp0pkgconf.py" %*
