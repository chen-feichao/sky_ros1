#!/usr/bin/env python
# -*- coding: utf-8 -*-

"""
RTSP转HLS流媒体服务器
将RTSP视频流转换为HLS格式供Web浏览器播放
"""

import rospy
import subprocess
import os
import signal
import sys
from flask import Flask, Response, send_from_directory

app = Flask(__name__)
ffmpeg_process = None

def start_ffmpeg_stream(rtsp_url, output_dir):
    """启动ffmpeg将RTSP流转换为HLS"""
    global ffmpeg_process
    
    # 确保输出目录存在
    os.makedirs(output_dir, exist_ok=True)
    
    # ffmpeg命令：将RTSP转换为HLS
    cmd = [
        'ffmpeg',
        '-rtsp_transport', 'tcp',  # 使用TCP传输，更稳定
        '-i', rtsp_url,
        '-c:v', 'libx264',  # 视频编码
        '-c:a', 'aac',      # 音频编码
        '-hls_time', '2',  # HLS段时长（秒）
        '-hls_list_size', '5',  # HLS播放列表大小
        '-hls_flags', 'delete_segments',  # 自动删除旧段
        '-hls_segment_filename', f'{output_dir}/segment_%03d.ts',
        '-f', 'hls',
        f'{output_dir}/playlist.m3u8'
    ]
    
    try:
        ffmpeg_process = subprocess.Popen(
            cmd,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE
        )
        rospy.loginfo(f'FFmpeg进程已启动，RTSP: {rtsp_url}')
        return True
    except Exception as e:
        rospy.logerr(f'启动FFmpeg失败: {e}')
        return False

def stop_ffmpeg_stream():
    """停止ffmpeg进程"""
    global ffmpeg_process
    if ffmpeg_process:
        try:
            ffmpeg_process.terminate()
            ffmpeg_process.wait(timeout=5)
            rospy.loginfo('FFmpeg进程已停止')
        except:
            ffmpeg_process.kill()
        ffmpeg_process = None

@app.route('/hls/<path:filename>')
def hls_files(filename):
    """提供HLS文件（.m3u8和.ts）"""
    output_dir = rospy.get_param('~hls_output_dir', '/tmp/hls')
    return send_from_directory(output_dir, filename)

@app.route('/hls/playlist.m3u8')
def playlist():
    """HLS播放列表"""
    output_dir = rospy.get_param('~hls_output_dir', '/tmp/hls')
    return send_from_directory(output_dir, 'playlist.m3u8', 
                               mimetype='application/vnd.apple.mpegurl')

def signal_handler(sig, frame):
    """信号处理"""
    stop_ffmpeg_stream()
    sys.exit(0)

if __name__ == '__main__':
    rospy.init_node('rtsp_to_hls', anonymous=True)
    
    # 注册信号处理
    signal.signal(signal.SIGINT, signal_handler)
    signal.signal(signal.SIGTERM, signal_handler)
    
    # 获取ROS参数
    rtsp_url = rospy.get_param('~rtsp_url', 'rtsp://example.com/stream')
    hls_output_dir = rospy.get_param('~hls_output_dir', '/tmp/hls')
    host = rospy.get_param('~host', '0.0.0.0')
    port = rospy.get_param('~port', 5001)
    
    # 启动ffmpeg流转换
    if start_ffmpeg_stream(rtsp_url, hls_output_dir):
        rospy.loginfo(f'启动HLS服务器: http://{host}:{port}')
        try:
            app.run(host=host, port=port, debug=False, threaded=True)
        except KeyboardInterrupt:
            pass
        finally:
            stop_ffmpeg_stream()
    else:
        rospy.logerr('无法启动RTSP转HLS服务')

