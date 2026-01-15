@echo off
setlocal enabledelayedexpansion

echo 开始转换 all-cop-music 文件夹中的所有 .etc 和 .cop 文件...
echo.

REM 设置源目录和目标目录
set "SOURCE_DIR=all-cop-music"
set "OUTPUT_DIR=all-cop-music-vgm"
set "CONVERTER=etc2vgm.exe"

REM 检查转换器是否存在
if not exist "%CONVERTER%" (
    echo 错误: 找不到 %CONVERTER%
    pause
    exit /b 1
)

REM 计数器
set count=0

REM 递归查找并转换所有 .etc 和 .cop 文件
for /r "%SOURCE_DIR%" %%f in (*.etc *.cop) do (
    REM 获取相对路径
    set "input_file=%%f"
    set "rel_path=%%f"
    
    REM 移除源目录前缀
    call set "rel_path=%%rel_path:%SOURCE_DIR%\=%%"
    
    REM 获取文件名和扩展名
    set "filename=%%~nf"
    set "ext=%%~xf"
    
    REM 创建输出目录结构
    set "output_dir=%OUTPUT_DIR%\%%~pf"
    if not exist "!output_dir!" mkdir "!output_dir!"
    
    REM 设置输出文件路径
    set "output_file=!output_dir!%%~nf.vgm"
    
    echo 转换: !input_file! -^> !output_file!
    
    REM 执行转换
    "%CONVERTER%" "!input_file!" "!output_file!"
    
    if !errorlevel! equ 0 (
        echo 成功转换: !output_file!
        set /a count+=1
    ) else (
        echo 转换失败: !input_file!
    )
    echo.
)

echo.
echo 转换完成! 共转换了 !count! 个文件。
pause