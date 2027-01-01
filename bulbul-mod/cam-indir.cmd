@echo off
rem Cam kontrollerini asıl deposundan indirir. Kod bu depoda tutulmaz, çünkü lisansı belirtilmemiş.
setlocal
set "DEPO=https://github.com/SoyBeanMilkx/imgui-liquid-glass"
set "SURUM=7dfa072d2b69ad57c031f32feaf111148e65116d"
set "YER=%TEMP%\bulbul_cam"
if exist "%YER%" rmdir /s /q "%YER%"
git init -q "%YER%" || exit /b 1
git -C "%YER%" fetch -q --depth 1 %DEPO% %SURUM% || exit /b 1
git -C "%YER%" checkout -q FETCH_HEAD || exit /b 1
robocopy "%YER%\src\ui" "%~dp0src\cam\ui" /E /NFL /NDL /NJH /NJS >nul
if errorlevel 8 exit /b 1
rmdir /s /q "%YER%"
echo Cam kontrolleri indirildi.
exit /b 0
