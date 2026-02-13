@echo off
pushd "%~dp0"
echo Building ...
if not exist build\ mkdir build\
cd build\
rc /nologo /fo icon.res ..\assets\icon.rc
cl /Fe:blur-esque.exe /nologo /Fo:blur-esque.obj ..\main.c icon.res /Zi
echo Build success!
popd