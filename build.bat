@echo off

IF NOT DEFINED COMP_INIT (
    call "D:\Program Files\Microsoft Visual Studio\22\VC\Auxiliary\Build\vcvars64.bat"
    SET COMP_INIT=1
)

mkdir build
pushd build

rem COMPILER, add /FA for dissassembly
cl -Zi -EHsc /MP /Ox /I"..\src" ^
-c ..\src\win32\win32_main.cpp ..\src\win32\win32_file.cpp ^
   ..\src\math\vec2.cpp ..\src\math\vec3.cpp ..\src\math\vec4.cpp ^
   ..\src\math\mat44.cpp ..\src\file\file.cpp ..\src\sprite.cpp ^
   ..\src\memory.cpp ..\src\night_guy.cpp ..\src\renderer\renderer.cpp

rem LINKER
link /INCREMENTAL win32_main.obj win32_file.obj ^
vec2.obj vec3.obj vec4.obj mat44.obj file.obj ^
sprite.obj memory.obj night_guy.obj renderer.obj ^
user32.lib Gdi32.lib ^
d3d12.lib dxgi.lib d3dcompiler.lib

start "Stitcher" win32_main.exe
popd


