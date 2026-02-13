@echo off
pushd "%~dp0"
if not exist build\blur-esque.exe (
  call .\build.cmd
)

if exist build\blur-esque.exe (
  build\blur-esque.exe
)
popd