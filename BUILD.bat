@echo off
rem Bulbul (Life Pass Filter) - local Windows build.
rem Needs: Visual Studio 2022 (or Build Tools) with "Desktop development with C++", CMake and Git in PATH.
setlocal
cd /d "%~dp0"
where cmake >nul 2>nul || (echo CMake not found. Install it from cmake.org and tick "Add to PATH". & pause & exit /b 1)
where git >nul 2>nul || (echo Git not found. Install it from git-scm.com. & pause & exit /b 1)

cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DBULBUL_BUILD_TESTS=ON || goto :fail
cmake --build build --config Release --parallel || goto :fail
ctest --test-dir build -C Release --output-on-failure || goto :fail

if exist "Bulbul.vst3" rmdir /s /q "Bulbul.vst3"
xcopy /e /i /q "build\LPF_Bulbul_artefacts\Release\VST3\Bulbul.vst3" "Bulbul.vst3" >nul
copy /y "build\LPF_Bulbul_artefacts\Release\Standalone\Bulbul.exe" . >nul
echo.
echo Done. Copy "Bulbul.vst3" to C:\Program Files\Common Files\VST3 and rescan in Reaper.
pause
exit /b 0

:fail
echo.
echo The build failed: see the messages above.
pause
exit /b 1
