@echo off
rem Visual Studio 2022 ya da yenisi, "C++ ile masaüstü geliştirme" bileşeniyle gerekir.
setlocal
if not exist "%~dp0src\cam\ui" call "%~dp0cam-indir.cmd" || exit /b 1
set "VS="
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS echo Visual Studio C++ araclari bulunamadi.& exit /b 1
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
if not exist "%~dp0ara\cam" mkdir "%~dp0ara\cam"
if not exist "%~dp0cikti" mkdir "%~dp0cikti"
rem Uzun yollar sorun çıkarmasın diye kısa bir bağlantıdan derlenir.
set "KISA=%TEMP%\bulbul_derle"
if exist "%KISA%" rmdir "%KISA%"
mklink /J "%KISA%" "%~dp0." >nul || exit /b 1
pushd "%KISA%\src"
call :derle
set SONUC=%errorlevel%
popd
rmdir "%KISA%"
exit /b %SONUC%

:derle
for %%s in (vs:VsTam ps:PsBulanik vs:VsCam ps:PsCam) do for /f "tokens=1,2 delims=:" %%a in ("%%s") do (
  fxc /nologo /O3 /T %%a_5_0 /E %%b /Vn g_%%b /Fh ..\ara\%%b.h cam\cam.hlsl >nul || exit /b 1
)
set SECENEK=/nologo /utf-8 /std:c++17 /O2 /MT /W3 /EHsc /MP /DUNICODE /D_UNICODE /DNOMINMAX /DNDEBUG /Iimgui /Icam
cl %SECENEK% /c imgui\imgui.cpp imgui\imgui_draw.cpp imgui\imgui_tables.cpp imgui\imgui_widgets.cpp imgui\imgui_impl_dx11.cpp cam\cam_dx11.cpp @cam\dosyalar.rsp /Fo..\ara\cam\ || exit /b 1
cl %SECENEK% /LD ana.cpp kasa.cpp tarti.cpp otomatik.cpp koli.cpp siparis.cpp gun.cpp temizlik.cpp stok.cpp fiyat.cpp dizme.cpp fare.cpp arayuz.cpp menu.cpp kanca.cpp ..\ara\cam\*.obj /Fo..\ara\ /Fe..\cikti\Bulbul.dll /link /IMPLIB:..\ara\Bulbul.lib user32.lib gdi32.lib || exit /b 1
cl /nologo /utf-8 /std:c++17 /O2 /MT /W3 /EHsc /DUNICODE /D_UNICODE baslat.cpp /Fo..\ara\ /Fe..\cikti\Bulbul.exe /link user32.lib || exit /b 1
exit /b 0
