# 机载平台-飞控消息交互说明

串口波特率921600



## 飞控状态 **vehicle_status**

AC→NX

频率：5hz

消息名：/mavros/state

消息类型：mavros_msgs/State

消息定义

```bash
std_msgs/Header header
bool connected
bool armed
bool guided
bool manual_input
string mode
uint8 system_status
```

mode定义

```xml
string MODE_PX4_MANUAL = MANUAL
string MODE_PX4_ACRO = ACRO
string MODE_PX4_ALTITUDE = ALTCTL
string MODE_PX4_POSITION = POSCTL
string MODE_PX4_OFFBOARD = OFFBOARD
string MODE_PX4_STABILIZED = STABILIZED
string MODE_PX4_RATTITUDE = RATTITUDE
string MODE_PX4_MISSION = AUTO.MISSION
string MODE_PX4_LOITER = AUTO.LOITER
string MODE_PX4_RTL = AUTO.RTL
string MODE_PX4_LAND = AUTO.LAND
string MODE_PX4_RTGS = AUTO.RTGS
string MODE_PX4_READY = AUTO.READY
string MODE_PX4_TAKEOFF = AUTO.TAKEOFF
```

system_status定义如下

```xml
<enum name="MAV_STATE">
      <entry value="0" name="MAV_STATE_UNINIT">
        <description>Uninitialized system, state is unknown.</description>
      </entry>
      <entry value="1" name="MAV_STATE_BOOT">
        <description>System is booting up.</description>
      </entry>
      <entry value="2" name="MAV_STATE_CALIBRATING">
        <description>System is calibrating and not flight-ready.</description>
      </entry>
      <entry value="3" name="MAV_STATE_STANDBY">
        <description>System is grounded and on standby. It can be launched any time.</description>
      </entry>
      <entry value="4" name="MAV_STATE_ACTIVE">
        <description>System is active and might be already airborne. Motors are engaged.</description>
      </entry>
      <entry value="5" name="MAV_STATE_CRITICAL">
        <description>System is in a non-normal flight mode. It can however still navigate.</description>
      </entry>
      <entry value="6" name="MAV_STATE_EMERGENCY">
        <description>System is in a non-normal flight mode. It lost control over parts or over the whole airframe. It is in mayday and going down.</description>
      </entry>
      <entry value="7" name="MAV_STATE_POWEROFF">
        <description>System just initialized its power-down sequence, will shut down now.</description>
      </entry>
      <entry value="8" name="MAV_STATE_FLIGHT_TERMINATION">
        <description>System is terminating itself.</description>
      </entry>
    </enum>
```

## imu数据 

AC→NX

频率：100hz

消息名：mavros/imu/data

消息类型：sensor_msgs/Imu 

消息定义:四元数、角速度及协方差、加速度及协方差

```xml
# This is a message to hold data from an IMU (Inertial Measurement Unit)
#
# Accelerations should be in m/s^2 (not in g's), and rotational velocity should be in rad/sec
#
# If the covariance of the measurement is known, it should be filled in (if all you know is the 
# variance of each measurement, e.g. from the datasheet, just put those along the diagonal)
# A covariance matrix of all zeros will be interpreted as "covariance unknown", and to use the
# data a covariance will have to be assumed or gotten from some other source
#
# If you have no estimate for one of the data elements (e.g. your IMU doesn't produce an orientation 
# estimate), please set element 0 of the associated covariance matrix to -1
# If you are interpreting this message, please check for a value of -1 in the first element of each 
# covariance matrix, and disregard the associated estimate.

Header header

geometry_msgs/Quaternion orientation
float64[9] orientation_covariance # Row major about x, y, z axes

geometry_msgs/Vector3 angular_velocity
float64[9] angular_velocity_covariance # Row major about x, y, z axes

geometry_msgs/Vector3 linear_acceleration
float64[9] linear_acceleration_covariance # Row major x, y zzhe 
```

### geometry_msgs/Vector3

```bash
# This represents a vector in free space. 
# It is only meant to represent a direction. Therefore, it does not
# make sense to apply a translation to it (e.g., when applying a 
# generic rigid transformation to a Vector3, tf2 will only apply the
# rotation). If you want your data to be translatable too, use the
# geometry_msgs/Point message instead.

float64 x
float64 y
float64 z
```

### geometry_msgs/Quaternion

```xml
# This represents an orientation in free space in quaternion form.

float64 x
float64 y
float64 z
float64 w
```



## 相对坐标系 uat_local_position

AC→NX

频率：50hz

消息名：/mavros/uat_local_position/uat_lpos

消息类型：mavros_msgs/UAT_Lpos 

消息定义

```xml
std_msgs/Header header

geometry_msgs/Vector3 ned_vel
geometry_msgs/Vector3 ned_pos
```

## 绝对坐标系 **uat_global_position**

AC→NX

频率：5hz

消息名：/mavros/uat_local_position/uat_gpos

消息类型：mavros_msgs/UAT_Gpos 

消息定义

```bash
std_msgs/Header header

int32 latitude      #units="degE7">latitude
int32 longitude     #units="degE7">longitude
int32 altitude      #units="cm" 
uint16 ground_speed #units="cm/s"
int16[3] ned_vel   #units="cm/s"
float32[3] pos_std  #units="m"
float32[3] vel_std  #units="m/s"

# <enum name="GPS_FIX_TYPE">
#     <description>Type of GPS fix</description>
#     <entry value="0" name="GPS_FIX_TYPE_NO_GPS">
#     <description>No GPS connected</description>
#     </entry>
#     <entry value="1" name="GPS_FIX_TYPE_NO_FIX">
#     <description>No position information, GPS is connected</description>
#     </entry>
#     <entry value="2" name="GPS_FIX_TYPE_2D_FIX">
#     <description>2D position</description>
#     </entry>
#     <entry value="3" name="GPS_FIX_TYPE_3D_FIX">
#     <description>3D position</description>
#     </entry>
#     <entry value="4" name="GPS_FIX_TYPE_DGPS">
#     <description>DGPS/SBAS aided 3D position</description>
#     </entry>
#     <entry value="5" name="GPS_FIX_TYPE_RTK_FLOAT">
#     <description>RTK float, 3D position</description>
#     </entry>
#     <entry value="6" name="GPS_FIX_TYPE_RTK_FIXED">
#     <description>RTK Fixed, 3D position</description>
#     </entry>
#     <entry value="7" name="GPS_FIX_TYPE_STATIC">
#     <description>Static fixed, typically used for base stations</description>
#     </entry>
#     <entry value="8" name="GPS_FIX_TYPE_PPP">
#     <description>PPP, 3D position.</description>
#     </entry>
# </enum>

uint8 fix_type
uint8 satellites_visible
```

## 机载平台状态 UAT_OffboardState

NX→AC

频率：1hz

消息名：/mavros/uat_local_position/uat_gpos

消息类型：mavros_msgs/UAT_OffboardState 

消息定义

温度及内存占用率

```xml
std_msgs/Header header

int8 tempratue  
uint8 cpuload
```

## 对频指令

AC→NX

服务名称 mavros/uat_misc/common_cmd

服务类型 mavros_msgs/UAT_CommonCtl

说明：

客户端发起

| 关键字段 | 说明 |
| --- | --- |
| cmd | CMD_TYPE_DATALINK_PAIR_CTL |
| param1 | true：对频使能标识 |

服务端响应

| 关键字段 | 说明 |
| --- | --- |
| res_cmd | 标识响应的消息名称 |
| ok | true:标识响应成功 |

```bash
#   cmd = VISION_DEEP_CTL = 3
#   param1: label="on/off"> vision deep distance enable
uint8 CMD_TYPE_VISION_DEEP_CTL = 3

#   cmd = VISION_OP_CTL = 4
#   param1: label="on/off"> optic flow enable
uint8 CMD_TYPE_VISION_OP_CTL = 4

#   cmd = VISION_PRECLAND_CTL = 5
#   param1: label="on/off"> 
uint8 CMD_TYPE_VISION_PRECLAND_CTL = 5

#   param1: label="1:enable"> 
uint8 CMD_TYPE_DATALINK_PAIR_CTL = 6

uint8 cmd 
int32 param1
int32 param2
int32 param3
float32 param4
float32 param5
float32 param6
float32 param7

---
bool ok
uint8 res_cmd
int32 param1
int32 param2
int32 param3
float32 param4
float32 param5
float32 param6
float32 param7
```