#!/bin/bash

echo "开始转换 all-cop-music 文件夹中的所有 .etc 和 .cop 文件..."
echo

# 设置源目录和目标目录
SOURCE_DIR="all-cop-music"
OUTPUT_DIR="all-cop-music-vgm"
CONVERTER="./etc2vgm.exe"

# 检查转换器是否存在
if [ ! -f "$CONVERTER" ]; then
    echo "错误: 找不到 $CONVERTER"
    exit 1
fi

# 计数器
count=0

# 递归查找并转换所有 .etc 和 .cop 文件
find "$SOURCE_DIR" -type f \( -name "*.etc" -o -name "*.cop" \) | while read file; do
    # 获取相对路径
    rel_path=${file#$SOURCE_DIR/}
    
    # 获取文件名和扩展名
    filename=$(basename "$file")
    dirname=$(dirname "$rel_path")
    basename="${filename%.*}"
    
    # 创建输出目录结构
    output_dir="$OUTPUT_DIR/$dirname"
    mkdir -p "$output_dir"
    
    # 设置输出文件路径
    output_file="$output_dir/$basename.vgm"
    
    echo "转换: $file -> $output_file"
    
    # 执行转换
    "$CONVERTER" "$file" "$output_file"
    
    if [ $? -eq 0 ]; then
        echo "成功转换: $output_file"
        count=$((count + 1))
    else
        echo "转换失败: $file"
    fi
    echo
done

echo
echo "转换完成!"