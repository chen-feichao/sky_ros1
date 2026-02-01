#!/bin/bash

# ROS Web控制界面启动脚本

# 获取脚本所在目录
SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
PKG_DIR="$(dirname "$SCRIPT_DIR")"
WS_DIR="$(dirname "$(dirname "$PKG_DIR")")"

# 颜色输出
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}========================================${NC}"
echo -e "${GREEN}  ROS Web控制界面启动脚本${NC}"
echo -e "${GREEN}========================================${NC}"

# 检查ROS环境
if [ -z "$ROS_DISTRO" ]; then
    echo -e "${YELLOW}警告: 未检测到ROS环境，尝试source setup.bash...${NC}"
    if [ -f "$WS_DIR/devel/setup.bash" ]; then
        source "$WS_DIR/devel/setup.bash"
        echo -e "${GREEN}已加载ROS环境${NC}"
    else
        echo -e "${RED}错误: 找不到devel/setup.bash，请先编译工作空间${NC}"
        exit 1
    fi
fi

# 检查Python依赖
echo -e "${YELLOW}检查Python依赖...${NC}"
python3 -c "import flask" 2>/dev/null
if [ $? -ne 0 ]; then
    echo -e "${YELLOW}Flask未安装，正在安装依赖...${NC}"
    pip3 install -r "$PKG_DIR/requirements.txt" --user
fi

# 检查ffmpeg（可选）
if ! command -v ffmpeg &> /dev/null; then
    echo -e "${YELLOW}警告: 未安装ffmpeg，RTSP视频流功能将不可用${NC}"
    echo -e "${YELLOW}安装命令: sudo apt-get install ffmpeg${NC}"
fi

# 获取本机IP地址
IP_ADDRESS=$(hostname -I | awk '{print $1}')
if [ -z "$IP_ADDRESS" ]; then
    IP_ADDRESS="localhost"
fi

echo -e "${GREEN}========================================${NC}"
echo -e "${GREEN}启动参数:${NC}"
echo -e "  工作空间: $WS_DIR"
echo -e "  本机IP: $IP_ADDRESS"
echo -e "${GREEN}========================================${NC}"

# 启动ROS Web服务器
echo -e "${GREEN}启动ROS Web服务器...${NC}"
rosrun ros_web_control ros_web_server.py _host:=0.0.0.0 _port:=5000 &
WEB_PID=$!

sleep 2

# 检查服务是否启动成功
if ps -p $WEB_PID > /dev/null; then
    echo -e "${GREEN}✓ Web服务器已启动 (PID: $WEB_PID)${NC}"
    echo -e "${GREEN}访问地址:${NC}"
    echo -e "  本地: ${GREEN}http://localhost:5000${NC}"
    echo -e "  局域网: ${GREEN}http://$IP_ADDRESS:5000${NC}"
else
    echo -e "${RED}✗ Web服务器启动失败${NC}"
    exit 1
fi

# 询问是否启动RTSP转HLS
echo ""
read -p "是否启动RTSP转HLS服务? (y/n): " -n 1 -r
echo ""
if [[ $REPLY =~ ^[Yy]$ ]]; then
    read -p "请输入RTSP地址 (例如: rtsp://192.168.1.100/stream): " RTSP_URL
    if [ ! -z "$RTSP_URL" ]; then
        echo -e "${GREEN}启动RTSP转HLS服务...${NC}"
        rosrun ros_web_control rtsp_to_hls.py _rtsp_url:="$RTSP_URL" _host:=0.0.0.0 _port:=5001 &
        HLS_PID=$!
        sleep 2
        if ps -p $HLS_PID > /dev/null; then
            echo -e "${GREEN}✓ HLS服务器已启动 (PID: $HLS_PID)${NC}"
            echo -e "${GREEN}HLS地址: http://$IP_ADDRESS:5001/hls/playlist.m3u8${NC}"
        else
            echo -e "${RED}✗ HLS服务器启动失败${NC}"
        fi
    fi
fi

echo ""
echo -e "${GREEN}========================================${NC}"
echo -e "${GREEN}服务运行中，按Ctrl+C停止${NC}"
echo -e "${GREEN}========================================${NC}"

# 等待中断信号
trap "echo -e '\n${YELLOW}正在停止服务...${NC}'; kill $WEB_PID 2>/dev/null; kill $HLS_PID 2>/dev/null; exit" INT TERM

# 等待进程结束
wait

