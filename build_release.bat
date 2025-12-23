@echo off

if not exist build\ (
    mkdir build
)

cl src/main.c src/window.c src/camera.c src/objects.c src/ray.c /Fo:build\ /Fe:build/main.exe /W4 /std:clatest /I vendor/cglm/include /Zi /Fd:build\ /O2 /Oi /Ot /GL /arch:AVX2 /fp:fast /DNDEBUG user32.lib gdi32.lib /link /OPT:REF /OPT:ICF /LTCG /RELEASE

echo.
