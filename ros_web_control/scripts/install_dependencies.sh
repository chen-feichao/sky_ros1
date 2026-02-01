#!/bin/bash

# ROS Web控制界面 - 依赖安装脚本

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
PKG_DIR="$(dirname "$SCRIPT_DIR")"

echo "=========================================="
echo "安装ROS Web控制界面Python依赖"
echo "=========================================="

# 检查Python3
if ! command -v python3 &> /dev/null; then
    echo "错误: 未找到python3"
    exit 1
fi

# 检查pip3
if ! command -v pip3 &> /dev/null; then
    echo "错误: 未找到pip3，正在尝试安装..."
    sudo apt-get update
    sudo apt-get install -y python3-pip
fi

# 安装依赖
echo "正在安装Python依赖..."
pip3 install -r "$PKG_DIR/requirements.txt" --user

if [ $? -eq 0 ]; then
    echo ""
    echo "=========================================="
    echo "✓ 依赖安装成功！"
    echo "=========================================="
    echo ""
    echo "验证安装..."
    python3 -c "import flask; import flask_cors; import flask_socketio; print('✓ 所有依赖已正确安装')"
else
    echo ""
    echo "=========================================="
    echo "✗ 依赖安装失败"
    echo "=========================================="
    exit 1
fi

