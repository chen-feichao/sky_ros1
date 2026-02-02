#!/usr/bin/env python
# -*- coding: utf-8 -*-

"""
ROS Web控制服务器
提供HTTP API和WebSocket接口用于控制ROS话题和服务
"""

import rospy
import json
import threading
import os
import time
import socket
import subprocess
from flask import Flask, render_template, request, jsonify
from flask_cors import CORS
from flask_socketio import SocketIO, emit
import std_msgs.msg
import geometry_msgs.msg
from mavros_msgs.msg import State
from mavros_msgs.srv import SetMode, CommandBool, CommandInt

# 尝试导入psutil（可选依赖）
try:
    import psutil
    PSUTIL_AVAILABLE = True
except ImportError:
    PSUTIL_AVAILABLE = False
    rospy.logwarn('psutil未安装，端口自动释放功能可能受限。安装命令: pip3 install psutil --user')

# ROS节点初始化
rospy.init_node('ros_web_server', anonymous=True)

# 控制命令枚举
class ControlCommand:
    """控制命令枚举 - 使用MAV_CMD自定义命令范围 (400-499)"""
    OPEN_ROLLER_DOOR = 400      # 开卷帘门
    CLOSE_ROLLER_DOOR = 401     # 关卷帘门
    OPEN_UPPER_CABINET = 402    # 开上柜门
    OPEN_MIDDLE_CABINET = 403   # 开中柜门
    OPEN_LOWER_CABINET = 404    # 开下柜门
    RELEASE_AIRCRAFT = 405      # 释放飞行器
    RETRACT_AIRCRAFT = 406      # 收纳飞行器
    OPEN_DISCHARGE_DOOR = 407   # 开下料门
    CLOSE_DISCHARGE_DOOR = 408  # 关下料门
    ADJUST_CARGO = 409          # 货物调整
    
    # 命令名称映射
    COMMAND_NAMES = {
        OPEN_ROLLER_DOOR: "开卷帘门",
        CLOSE_ROLLER_DOOR: "关卷帘门",
        OPEN_UPPER_CABINET: "开上柜门",
        OPEN_MIDDLE_CABINET: "开中柜门",
        OPEN_LOWER_CABINET: "开下柜门",
        RELEASE_AIRCRAFT: "释放飞行器",
        RETRACT_AIRCRAFT: "收纳飞行器",
        OPEN_DISCHARGE_DOOR: "开下料门",
        CLOSE_DISCHARGE_DOOR: "关下料门",
        ADJUST_CARGO: "货物调整"
    }
    
    @classmethod
    def get_name(cls, command_id):
        """获取命令名称"""
        return cls.COMMAND_NAMES.get(command_id, f"未知命令({command_id})")

# 获取ROS包路径
web_path = None
try:
    import rospkg
    rospack = rospkg.RosPack()
    pkg_path = rospack.get_path('ros_web_control')
    # 尝试多个可能的路径
    possible_paths = [
        os.path.join(pkg_path, 'web'),  # src目录
        os.path.join(pkg_path, '..', '..', 'share', 'ros_web_control', 'web'),  # install目录相对路径
    ]
    # 尝试install_isolated绝对路径
    install_path = os.path.join(os.path.expanduser('~'), 'Sky_Pillar_ws', 'install_isolated', 'share', 'ros_web_control', 'web')
    if os.path.exists(install_path):
        possible_paths.insert(0, install_path)
    
    for path in possible_paths:
        abs_path = os.path.abspath(path)
        if os.path.exists(abs_path):
            web_path = abs_path
            break
    
    if web_path is None:
        # 最后尝试：从脚本位置推断
        script_dir = os.path.dirname(os.path.abspath(__file__))
        # 如果是install目录，路径结构不同
        if 'install' in script_dir:
            # install_isolated/lib/ros_web_control/ros_web_server.py -> install_isolated/share/ros_web_control/web
            web_path = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(script_dir))), 'share', 'ros_web_control', 'web')
        else:
            # src目录结构
            web_path = os.path.join(os.path.dirname(script_dir), 'web')
        
        if not os.path.exists(web_path):
            rospy.logerr(f'无法找到web目录！尝试的路径: {web_path}')
            raise FileNotFoundError(f'Web目录不存在: {web_path}')
            
except Exception as e:
    rospy.logerr(f'获取web路径失败: {e}')
    # 最后的fallback：从脚本位置推断
    script_dir = os.path.dirname(os.path.abspath(__file__))
    if 'install' in script_dir:
        # install_isolated/lib/ros_web_control/ros_web_server.py -> install_isolated/share/ros_web_control/web
        web_path = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(script_dir))), 'share', 'ros_web_control', 'web')
    else:
        # src目录结构
        web_path = os.path.join(os.path.dirname(script_dir), 'web')
    
    if not os.path.exists(web_path):
        rospy.logerr(f'Fallback路径也不存在: {web_path}')
        # 尝试绝对路径
        # 从脚本位置推断install目录
        script_dir = os.path.dirname(os.path.abspath(__file__))
        if 'install' in script_dir:
            install_base = os.path.dirname(os.path.dirname(os.path.dirname(script_dir)))
            install_web_path = os.path.join(install_base, 'share', 'ros_web_control', 'web')
        else:
            install_web_path = None
        if os.path.exists(install_web_path):
            web_path = install_web_path
            rospy.loginfo(f'使用绝对路径: {web_path}')

if web_path and os.path.exists(web_path):
    rospy.loginfo(f'Web目录路径: {web_path}')
else:
    rospy.logerr('无法找到web目录，Flask应用可能无法正常工作！')
    # 设置默认路径，避免Flask初始化失败
    if web_path is None:
        web_path = '/tmp'  # 临时路径，至少让Flask能启动
        rospy.logwarn('使用临时路径，请检查web目录配置')

app = Flask(__name__, 
            template_folder=web_path if web_path else None,
            static_folder=web_path if web_path else None)
CORS(app)
# 配置SocketIO允许端口重用
socketio = SocketIO(app, cors_allowed_origins="*", allow_unsafe_werkzeug=True)

# 全局变量存储发布者和订阅者
publishers = {}
subscribers = {}
service_clients = {}

# 话题订阅回调
def topic_callback(msg, topic_name):
    """将ROS消息转换为JSON并通过WebSocket发送"""
    try:
        # 根据消息类型转换
        if hasattr(msg, '__dict__'):
            msg_dict = {}
            for field in msg.__slots__:
                value = getattr(msg, field)
                if hasattr(value, '__dict__'):
                    msg_dict[field] = str(value)
                else:
                    msg_dict[field] = value
            socketio.emit('topic_data', {
                'topic': topic_name,
                'data': msg_dict
            })
        else:
            socketio.emit('topic_data', {
                'topic': topic_name,
                'data': str(msg)
            })
    except Exception as e:
        rospy.logerr(f"Error in topic callback: {e}")

@app.route('/')
def index():
    """主页面"""
    return render_template('index.html')

@app.route('/custom')
def custom():
    """自定义控制页面"""
    return render_template('custom.html')

@app.route('/api/topics', methods=['GET'])
def get_topics():
    """获取所有可用的话题列表"""
    try:
        topics = rospy.get_published_topics()
        return jsonify({
            'success': True,
            'topics': [{'name': name, 'type': msg_type} for name, msg_type in topics]
        })
    except Exception as e:
        return jsonify({'success': False, 'error': str(e)}), 500

@app.route('/api/services', methods=['GET'])
def get_services():
    """获取所有可用的服务列表"""
    try:
        services = rospy.get_service_list()
        return jsonify({
            'success': True,
            'services': [{'name': name} for name in services]
        })
    except Exception as e:
        return jsonify({'success': False, 'error': str(e)}), 500

@app.route('/api/publish', methods=['POST'])
def publish_topic():
    """发布消息到指定话题"""
    try:
        data = request.json
        topic_name = data.get('topic')
        msg_type = data.get('type')
        msg_data = data.get('data', {})
        
        if not topic_name:
            return jsonify({'success': False, 'error': '话题名称不能为空'}), 400
        
        # 创建或获取发布者
        if topic_name not in publishers:
            if msg_type == 'std_msgs/String':
                publishers[topic_name] = rospy.Publisher(topic_name, std_msgs.msg.String, queue_size=10)
            elif msg_type == 'geometry_msgs/Twist':
                publishers[topic_name] = rospy.Publisher(topic_name, geometry_msgs.msg.Twist, queue_size=10)
            elif msg_type == 'std_msgs/Bool':
                publishers[topic_name] = rospy.Publisher(topic_name, std_msgs.msg.Bool, queue_size=10)
            else:
                # 默认使用String类型
                publishers[topic_name] = rospy.Publisher(topic_name, std_msgs.msg.String, queue_size=10)
        
        # 发布消息
        pub = publishers[topic_name]
        if isinstance(pub, rospy.Publisher):
            msg_type_class = pub.data_class
            msg = msg_type_class()
            
            if msg_type == 'std_msgs/String':
                msg.data = msg_data.get('data', '')
            elif msg_type == 'geometry_msgs/Twist':
                msg.linear.x = msg_data.get('linear', {}).get('x', 0.0)
                msg.linear.y = msg_data.get('linear', {}).get('y', 0.0)
                msg.linear.z = msg_data.get('linear', {}).get('z', 0.0)
                msg.angular.x = msg_data.get('angular', {}).get('x', 0.0)
                msg.angular.y = msg_data.get('angular', {}).get('y', 0.0)
                msg.angular.z = msg_data.get('angular', {}).get('z', 0.0)
            elif msg_type == 'std_msgs/Bool':
                msg.data = msg_data.get('data', False)
            
            pub.publish(msg)
            return jsonify({'success': True, 'message': f'消息已发布到 {topic_name}'})
        
        return jsonify({'success': False, 'error': '发布者创建失败'}), 500
        
    except Exception as e:
        rospy.logerr(f"发布消息错误: {e}")
        return jsonify({'success': False, 'error': str(e)}), 500

@app.route('/api/subscribe', methods=['POST'])
def subscribe_topic():
    """订阅话题"""
    try:
        data = request.json
        topic_name = data.get('topic')
        
        if not topic_name:
            return jsonify({'success': False, 'error': '话题名称不能为空'}), 400
        
        if topic_name not in subscribers:
            # 尝试订阅，使用通用消息类型
            try:
                sub = rospy.Subscriber(topic_name, rospy.AnyMsg, 
                                      lambda msg: topic_callback(msg, topic_name))
                subscribers[topic_name] = sub
                return jsonify({'success': True, 'message': f'已订阅话题 {topic_name}'})
            except Exception as e:
                return jsonify({'success': False, 'error': f'订阅失败: {str(e)}'}), 500
        else:
            return jsonify({'success': True, 'message': f'话题 {topic_name} 已订阅'})
            
    except Exception as e:
        rospy.logerr(f"订阅话题错误: {e}")
        return jsonify({'success': False, 'error': str(e)}), 500

@app.route('/api/unsubscribe', methods=['POST'])
def unsubscribe_topic():
    """取消订阅话题"""
    try:
        data = request.json
        topic_name = data.get('topic')
        
        if topic_name in subscribers:
            subscribers[topic_name].unregister()
            del subscribers[topic_name]
            return jsonify({'success': True, 'message': f'已取消订阅 {topic_name}'})
        else:
            return jsonify({'success': False, 'error': '话题未订阅'}), 404
            
    except Exception as e:
        return jsonify({'success': False, 'error': str(e)}), 500

@app.route('/api/control_command', methods=['POST'])
def control_command():
    """调用控制命令（使用command_int服务）"""
    try:
        data = request.json
        command_id = data.get('command_id')
        
        if command_id is None:
            return jsonify({'success': False, 'error': '命令ID不能为空'}), 400
        
        # 调用command_int服务
        try:
            command_int = rospy.ServiceProxy('/mavros/cmd/command_int', CommandInt)
            response = command_int(
                broadcast=False,
                frame=3,  # MAV_FRAME_GLOBAL_RELATIVE_ALT
                command=command_id,
                current=0,
                autocontinue=0,
                param1=0.0,
                param2=0.0,
                param3=0.0,
                param4=0.0,
                x=0,
                y=0,
                z=0.0
            )
            
            command_name = ControlCommand.get_name(command_id)
            return jsonify({
                'success': response.success,
                'message': f'{command_name} {"成功" if response.success else "失败"}',
                'command_id': command_id,
                'command_name': command_name
            })
        except Exception as e:
            rospy.logerr(f"调用command_int失败: {e}")
            return jsonify({'success': False, 'error': str(e)}), 500
            
    except Exception as e:
        rospy.logerr(f"控制命令错误: {e}")
        return jsonify({'success': False, 'error': str(e)}), 500

@app.route('/api/call_service', methods=['POST'])
def call_service():
    """调用ROS服务"""
    try:
        data = request.json
        service_name = data.get('service')
        service_type = data.get('type', '')
        request_data = data.get('request', {})
        
        if not service_name:
            return jsonify({'success': False, 'error': '服务名称不能为空'}), 400
        
        # 根据服务类型调用
        if service_name == '/mavros/set_mode':
            try:
                set_mode = rospy.ServiceProxy(service_name, SetMode)
                mode = request_data.get('mode', '')
                response = set_mode(custom_mode=mode)
                return jsonify({
                    'success': response.mode_sent,
                    'message': f'设置模式: {mode}'
                })
            except Exception as e:
                return jsonify({'success': False, 'error': str(e)}), 500
        
        elif service_name == '/mavros/cmd/arming':
            try:
                arming = rospy.ServiceProxy(service_name, CommandBool)
                arm = request_data.get('value', False)
                response = arming(value=arm)
                return jsonify({
                    'success': response.success,
                    'message': f'{"上锁" if arm else "解锁"} {"成功" if response.success else "失败"}'
                })
            except Exception as e:
                return jsonify({'success': False, 'error': str(e)}), 500
        
        elif service_name == '/mavros/cmd/command_int':
            try:
                command_int = rospy.ServiceProxy(service_name, CommandInt)
                # 获取命令参数
                command_id = request_data.get('command', 0)
                param1 = request_data.get('param1', 0.0)
                param2 = request_data.get('param2', 0.0)
                param3 = request_data.get('param3', 0.0)
                param4 = request_data.get('param4', 0.0)
                x = request_data.get('x', 0)
                y = request_data.get('y', 0)
                z = request_data.get('z', 0.0)
                frame = request_data.get('frame', 3)  # MAV_FRAME_GLOBAL_RELATIVE_ALT
                broadcast = request_data.get('broadcast', False)
                
                response = command_int(
                    broadcast=broadcast,
                    frame=frame,
                    command=command_id,
                    current=0,
                    autocontinue=0,
                    param1=param1,
                    param2=param2,
                    param3=param3,
                    param4=param4,
                    x=x,
                    y=y,
                    z=z
                )
                
                command_name = ControlCommand.get_name(command_id)
                return jsonify({
                    'success': response.success,
                    'message': f'{command_name} {"成功" if response.success else "失败"}'
                })
            except Exception as e:
                rospy.logerr(f"调用command_int失败: {e}")
                return jsonify({'success': False, 'error': str(e)}), 500
        
        else:
            # 通用服务调用（需要根据实际服务类型扩展）
            return jsonify({
                'success': False,
                'error': f'服务 {service_name} 需要特定实现'
            }), 501
            
    except Exception as e:
        rospy.logerr(f"调用服务错误: {e}")
        return jsonify({'success': False, 'error': str(e)}), 500

@socketio.on('connect')
def handle_connect():
    """WebSocket连接处理"""
    rospy.loginfo('Web客户端已连接')
    emit('status', {'message': '已连接到ROS Web服务器'})

@socketio.on('disconnect')
def handle_disconnect():
    """WebSocket断开处理"""
    rospy.loginfo('Web客户端已断开')

def find_free_port(start_port, max_attempts=10):
    """查找可用端口"""
    import socket
    for i in range(max_attempts):
        port = start_port + i
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        try:
            sock.bind(('0.0.0.0', port))
            sock.close()
            return port
        except OSError:
            continue
    return None

def get_local_ip():
    """获取本机局域网IP地址"""
    import socket
    try:
        # 连接到一个远程地址（不实际发送数据）来获取本机IP
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.connect(('8.8.8.8', 80))
        ip = s.getsockname()[0]
        s.close()
        return ip
    except Exception:
        try:
            # 备用方法：获取主机名对应的IP
            hostname = socket.gethostname()
            ip = socket.gethostbyname(hostname)
            return ip
        except Exception:
            return 'localhost'

def kill_process_on_port(port):
    """终止占用指定端口的进程"""
    if not PSUTIL_AVAILABLE:
        # 如果没有psutil，尝试使用lsof和kill命令
        try:
            result = subprocess.run(['lsof', '-ti', f':{port}'], 
                                  capture_output=True, text=True, timeout=2)
            if result.returncode == 0 and result.stdout.strip():
                pids = result.stdout.strip().split('\n')
                for pid_str in pids:
                    try:
                        pid = int(pid_str)
                        # 检查进程命令
                        proc_info = subprocess.run(['ps', '-p', str(pid), '-o', 'cmd='], 
                                                 capture_output=True, text=True, timeout=1)
                        cmdline = proc_info.stdout.strip()
                        if 'ros_web_server' in cmdline or 'ros_web_control' in cmdline:
                            rospy.logwarn(f'发现占用端口{port}的进程 (PID: {pid}): {cmdline}')
                            subprocess.run(['kill', str(pid)], timeout=2)
                            time.sleep(0.5)
                            # 检查是否成功
                            check = subprocess.run(['kill', '-0', str(pid)], 
                                                  capture_output=True, timeout=1)
                            if check.returncode != 0:
                                rospy.loginfo(f'已终止进程 PID: {pid}')
                                return True
                            else:
                                subprocess.run(['kill', '-9', str(pid)], timeout=2)
                                rospy.logwarn(f'强制终止进程 PID: {pid}')
                                return True
                    except (ValueError, subprocess.TimeoutExpired, subprocess.SubprocessError):
                        continue
        except (FileNotFoundError, subprocess.TimeoutExpired, Exception) as e:
            rospy.logwarn(f'使用lsof查找进程失败: {e}')
        return False
    
    # 使用psutil的方法
    try:
        # 方法1: 使用lsof查找占用端口的进程
        result = subprocess.run(['lsof', '-ti', f':{port}'], 
                              capture_output=True, text=True, timeout=2)
        if result.returncode == 0 and result.stdout.strip():
            pids = result.stdout.strip().split('\n')
            for pid_str in pids:
                try:
                    pid = int(pid_str)
                    # 检查进程是否存在
                    proc = psutil.Process(pid)
                    # 检查是否是ros_web_server相关进程
                    cmdline = ' '.join(proc.cmdline())
                    if 'ros_web_server' in cmdline or 'ros_web_control' in cmdline:
                        rospy.logwarn(f'发现占用端口{port}的进程 (PID: {pid}): {cmdline}')
                        proc.terminate()
                        try:
                            proc.wait(timeout=3)
                            rospy.loginfo(f'已终止进程 PID: {pid}')
                            return True
                        except psutil.TimeoutExpired:
                            proc.kill()
                            rospy.logwarn(f'强制终止进程 PID: {pid}')
                            return True
                    else:
                        rospy.logwarn(f'端口{port}被其他进程占用 (PID: {pid}): {cmdline}')
                        rospy.logwarn('该进程不是ros_web_server，请手动处理')
                        return False
                except (psutil.NoSuchProcess, ValueError) as e:
                    continue
    except (subprocess.TimeoutExpired, FileNotFoundError, Exception) as e:
        rospy.logwarn(f'使用lsof查找进程失败: {e}')
    
    try:
        # 方法2: 使用psutil直接查找
        for proc in psutil.process_iter(['pid', 'name', 'cmdline']):
            try:
                for conn in proc.connections():
                    if conn.laddr.port == port:
                        cmdline = ' '.join(proc.info['cmdline']) if proc.info['cmdline'] else proc.info['name']
                        if 'ros_web_server' in cmdline or 'ros_web_control' in cmdline:
                            rospy.logwarn(f'发现占用端口{port}的进程 (PID: {proc.info["pid"]}): {cmdline}')
                            proc.terminate()
                            try:
                                proc.wait(timeout=3)
                                rospy.loginfo(f'已终止进程 PID: {proc.info["pid"]}')
                                return True
                            except psutil.TimeoutExpired:
                                proc.kill()
                                rospy.logwarn(f'强制终止进程 PID: {proc.info["pid"]}')
                                return True
            except (psutil.NoSuchProcess, psutil.AccessDenied, psutil.ZombieProcess):
                continue
    except Exception as e:
        rospy.logwarn(f'使用psutil查找进程失败: {e}')
    
    return False

if __name__ == '__main__':
    try:
        # 获取ROS参数配置
        host = rospy.get_param('~host', '0.0.0.0')
        requested_port = rospy.get_param('~port', 6055)
        
        # 检查端口是否可用（只检查是否有其他进程绑定，不检查客户端连接）
        # 注意：服务器绑定端口是正常的，我们只检查是否有其他ros_web_server进程在运行
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)  # 允许端口重用
        
        try:
            # 尝试绑定端口，如果失败说明端口被其他进程占用
            sock.bind(('0.0.0.0', requested_port))
            sock.close()
            port = requested_port
            rospy.loginfo(f'端口 {requested_port} 可用')
        except OSError as e:
            sock.close()
            # 端口被占用，检查是否是自己的进程
            rospy.logwarn(f'端口 {requested_port} 已被占用，检查占用进程...')
            
            # 只尝试释放ros_web_server相关的进程
            if kill_process_on_port(requested_port):
                rospy.loginfo('已释放端口，等待1秒后重试...')
                time.sleep(1)
                # 再次尝试绑定
                sock2 = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
                sock2.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
                try:
                    sock2.bind(('0.0.0.0', requested_port))
                    sock2.close()
                    port = requested_port
                    rospy.loginfo(f'端口 {requested_port} 现在可用')
                except OSError:
                    sock2.close()
                    rospy.logerr(f'端口 {requested_port} 仍被其他进程占用')
                    rospy.logerr('请手动停止占用该端口的程序，或使用其他端口')
                    rospy.signal_shutdown('端口被占用且无法释放')
                    exit(1)
            else:
                rospy.logerr(f'端口 {requested_port} 被其他进程占用，且不是ros_web_server进程')
                rospy.logerr('请手动停止占用该端口的程序，或使用其他端口')
                rospy.signal_shutdown('端口被其他进程占用')
                exit(1)
        
        # 获取本机IP地址用于显示
        local_ip = get_local_ip()
        
        rospy.loginfo('=' * 60)
        rospy.loginfo('ROS Web控制服务器已启动')
        rospy.loginfo('=' * 60)
        rospy.loginfo(f'本地访问: http://localhost:{port}')
        rospy.loginfo(f'局域网访问: http://{local_ip}:{port}')
        rospy.loginfo('=' * 60)
        
        # 使用SO_REUSEADDR选项，允许端口重用（用于快速重启）
        # 注意：这不会影响正常的客户端连接
        socketio.run(app, host=host, port=port, debug=False, 
                    allow_unsafe_werkzeug=True, use_reloader=False)
    except OSError as e:
        rospy.logerr(f'启动服务器失败: {e}')
        rospy.logerr('提示: 请检查端口是否被占用，或使用其他端口')
    except rospy.ROSInterruptException:
        pass

