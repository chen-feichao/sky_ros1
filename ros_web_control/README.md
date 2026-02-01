# ROS Web控制界面

一个基于Flask的ROS Web控制界面，支持：
- 📡 ROS话题发布和订阅
- 🔧 ROS服务调用
- 📹 RTSP视频流显示（通过HLS转换）
- 🌐 局域网访问支持

## 功能特性

- ✅ 实时话题发布和订阅
- ✅ ROS服务调用（支持mavros常用服务）
- ✅ WebSocket实时消息推送
- ✅ RTSP视频流转HLS播放
- ✅ 响应式Web界面
- ✅ 局域网访问支持

## 安装依赖

### 系统依赖

```bash
# 安装ffmpeg（用于RTSP转HLS）
sudo apt-get update
sudo apt-get install -y ffmpeg

# 安装Python依赖
pip install -r requirements.txt
# 或使用ROS环境
pip install flask flask-cors flask-socketio python-socketio
```

### ROS依赖

确保已安装以下ROS包：
- `rospy`
- `std_msgs`
- `geometry_msgs`
- `mavros_msgs`（如果使用mavros服务）

## 使用方法

### 方法1：使用launch文件启动（推荐）

```bash
# 编译工作空间
cd ~/Sky_Pillar_ws
catkin_make

# 启动服务
source devel/setup.bash
roslaunch ros_web_control ros_web_control.launch
```

### 方法2：直接运行Python脚本

```bash
# 启动Web服务器
rosrun ros_web_control ros_web_server.py _host:=0.0.0.0 _port:=5000

# 如果需要RTSP转HLS（在另一个终端）
rosrun ros_web_control rtsp_to_hls.py _rtsp_url:=rtsp://your-camera-ip/stream _port:=5001
```

### 访问Web界面

在浏览器中打开：
- 本地访问：`http://localhost:5000`
- 局域网访问：`http://<你的IP地址>:5000`

## 配置说明

### Web服务器参数

在launch文件中可以配置：
- `web_host`: Web服务器监听地址（默认：0.0.0.0，允许局域网访问）
- `web_port`: Web服务器端口（默认：5000）

### RTSP转HLS参数

- `rtsp_url`: RTSP视频流地址
- `hls_port`: HLS服务器端口（默认：5001）
- `hls_output_dir`: HLS文件输出目录（默认：/tmp/hls）

## RTSP视频流方案

### 方案1：HLS（HTTP Live Streaming）- 推荐

使用ffmpeg将RTSP转换为HLS格式，浏览器可以直接播放。

**优点：**
- 浏览器原生支持（Chrome、Safari）
- 延迟较低（2秒）
- 自适应码率

**缺点：**
- 需要ffmpeg
- 需要额外存储空间

### 方案2：WebRTC（实时性最好）

使用Janus Gateway或Kurento将RTSP转换为WebRTC。

**优点：**
- 延迟最低（<1秒）
- 实时性好

**缺点：**
- 配置复杂
- 需要额外的WebRTC服务器

### 方案3：MJPEG over HTTP（最简单）

使用ffmpeg将RTSP转换为MJPEG流。

**优点：**
- 实现简单
- 浏览器兼容性好

**缺点：**
- 带宽消耗大
- 延迟较高

## API接口

### REST API

- `GET /api/topics` - 获取所有话题列表
- `GET /api/services` - 获取所有服务列表
- `POST /api/publish` - 发布消息到话题
- `POST /api/subscribe` - 订阅话题
- `POST /api/unsubscribe` - 取消订阅话题
- `POST /api/call_service` - 调用ROS服务

### WebSocket事件

- `connect` - 连接事件
- `disconnect` - 断开事件
- `topic_data` - 话题数据推送
- `status` - 状态消息

## 示例：发布消息

```javascript
// 发布String消息
fetch('/api/publish', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({
        topic: '/test_topic',
        type: 'std_msgs/String',
        data: { data: 'Hello ROS' }
    })
});
```

## 示例：调用服务

```javascript
// 调用mavros设置模式服务
fetch('/api/call_service', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({
        service: '/mavros/set_mode',
        request: { mode: 'OFFBOARD' }
    })
});
```

## 防火墙配置

如果需要在局域网访问，确保防火墙允许相应端口：

```bash
# Ubuntu/Debian
sudo ufw allow 5000/tcp
sudo ufw allow 5001/tcp

# 或使用iptables
sudo iptables -A INPUT -p tcp --dport 5000 -j ACCEPT
sudo iptables -A INPUT -p tcp --dport 5001 -j ACCEPT
```

## 故障排除

### 1. 无法访问Web界面

- 检查防火墙设置
- 确认`host`参数设置为`0.0.0.0`（不是`localhost`）
- 检查端口是否被占用：`netstat -tuln | grep 5000`

### 2. RTSP视频无法播放

- 确认ffmpeg已安装：`ffmpeg -version`
- 检查RTSP地址是否正确
- 查看HLS服务器日志
- 尝试使用VLC播放器测试RTSP流

### 3. WebSocket连接失败

- 检查浏览器控制台错误
- 确认flask-socketio版本正确
- 检查ROS节点是否正常运行

## 扩展开发

### 添加新的消息类型支持

在`ros_web_server.py`的`publish_topic()`函数中添加新的消息类型处理。

### 添加新的服务支持

在`call_service()`函数中添加新的服务调用逻辑。

## 许可证

MIT License

## 贡献

欢迎提交Issue和Pull Request！

