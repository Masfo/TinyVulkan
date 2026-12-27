@echo off
setlocal
cd /d "%~dp0"

where glslangValidator >nul 2>nul || (
    echo glslangValidator was not found on PATH. 1>&2
    exit /b 1
)

set "temp_prefix=%TEMP%\tinyvulkan_%RANDOM%_%RANDOM%"
set "vertex_header=%temp_prefix%_vertex.h"
set "fragment_header=%temp_prefix%_fragment.h"
set "output_temp=src\triangle_shaders.tmp.h"

glslangValidator -V --target-env vulkan1.3 -Os -g0 --vn vertex_shader src\triangle.vert -o "%vertex_header%" || goto failed
glslangValidator -V --target-env vulkan1.3 -Os -g0 --vn fragment_shader src\triangle.frag -o "%fragment_header%" || goto failed

>"%output_temp%" echo #include ^<stdint.h^>|| goto failed
>>"%output_temp%" echo // glslangValidator -V --target-env vulkan1.3 -Os -g0 --vn vertex_shader src\triangle.vert -o ^<temporary-header^>|| goto failed
>>"%output_temp%" echo // glslangValidator -V --target-env vulkan1.3 -Os -g0 --vn fragment_shader src\triangle.frag -o ^<temporary-header^>|| goto failed
findstr /v /c:"#pragma once" "%vertex_header%" >>"%output_temp%"
findstr /v /c:"#pragma once" "%fragment_header%" >>"%output_temp%"
move /y "%output_temp%" src\triangle_shaders.h >nul || goto failed

del /q "%vertex_header%" "%fragment_header%"
exit /b 0

:failed
set "RESULT=%ERRORLEVEL%"
del /q "%vertex_header%" "%fragment_header%" "%output_temp%" 2>nul
exit /b %RESULT%
