@echo off
setlocal
set "_OLDCP="
for /f "tokens=2 delims=:" %%a in ('chcp') do set "_OLDCP=%%~a"
chcp 65001 >nul

if "%~1"=="" (
	echo 用法: alien-config [命令]
	echo 可用命令:
	echo 	backup  - 将注册表配置备份到当前目录（会生成 4 个 .reg 配置文件）。
	echo 	restore - 将当前目录的配置文件恢复到注册表。
	echo 	delete  - 从注册表中删除所有 Alien Tools 配置。
	goto :restore_cp
)

echo 正在执行 %~1...
if /i "%~1"=="backup" (
	reg export HKCU\Software\Alienfx_SDK afx-lights.reg
	reg export HKCU\Software\Alienfan afx-fans.reg
	reg export HKCU\Software\Alienfxgui afx-gui.reg
	reg export HKCU\Software\Alienfxmon afx-mon.reg
) else if /i "%~1"=="restore" (
	reg import afx-lights.reg
	reg import afx-fans.reg
	reg import afx-gui.reg
	reg import afx-mon.reg
) else if /i "%~1"=="delete" (
	reg delete HKCU\Software\Alienfx_SDK
	reg delete HKCU\Software\Alienfan
	reg delete HKCU\Software\Alienfxgui
	reg delete HKCU\Software\Alienfxmon
) else (
	echo 未知命令: %~1
	echo 请无参数运行 alien-config 查看可用命令。
	goto :restore_cp
)
echo 完成。

:restore_cp
if defined _OLDCP chcp %_OLDCP: =% >nul
endlocal
