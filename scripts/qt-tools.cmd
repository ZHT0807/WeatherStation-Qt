@echo off
set "PATH=C:\Qt\6.11.1\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;%PATH%"

echo qmake:
qmake -v
echo.

echo g++:
g++ --version
echo.

echo cmake:
cmake --version
echo.

echo ninja:
ninja --version
