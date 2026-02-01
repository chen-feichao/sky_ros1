# UAT MAVLINK 标准使用说明

## **原则说明**

为保证最大兼容性common.xml中不允许做任何修改，所有自增功能需要增加交互协议均在standard.xml中进行操作。

xml文件库库由飞控组及应用软件组共同维护，不允许私自增减，需双方对应人员达成一致后做增减操作。



文档编写时间为2022年9月　兼容开源飞控基线为v1.12.3

## 开源资源介绍

参考以下链接

[MAVSDK开发指南](https://mavlink.io/en/) :mavlink协议基本介绍

[MAVSDK](https://mavsdk.mavlink.io/develop/en/index.html):基于mavlink的SDK库，具有用于[C ++](https://mavsdk.mavlink.io/develop/en/cpp/)，[iOS](http://dronecode-sdk-swift.s3.eu-central-1.amazonaws.com/docs/master/index.html)，Python和Android的API 。

[MAVROS](http://wiki.ros.org/mavros) : MAVROS是ROS官方支持与mavlink设备间通信的ROS package

[MAVLIINK microservices](https://mavlink.io/en/services/): 定义mavlink系统可采用的交互操作协议，(飞控并非所有功能支持,使用前需与飞控开发人员确认当前飞控版本及是否支持实现)

## mavlink开源库目前使用情况

综合目前开发程度，涉及到的改动主要由两方面，messages类型和enums类型，其中enums类型中主要集中在MAV_CMD这一类中。

### messages类型：

目前使用为mavlink2.0版本（向下兼容1.0版本）.

id 1--413 common中已使用（其中180--229是给用户自定义预留），以及部分特殊使用部分（id均大于10000），自用mavlink messages范围180--229。

### enums类型：

MAV_CMD的31000--31999是用户自定义段。

# 飞控状态消息帧说明

#### #1 SYS_STATUS(系统状态)

此帧包含所有传感器实时自检的健康状态及电源的简单信息（电压　电流　剩余百分比，如需更详细电池信息，参考#147）

| 关键条目                        | 内容说明                     |
| ------------------------------- | ---------------------------- |
| onboard_control_sensors_present | 对应传感器或外设是否存在     |
| onboard_control_sensors_enabled | 对应传感器或外设是否使能     |
| onboard_control_sensors_health  | 对应传感器或外设是否健康可用 |
| load                            | cpu占用率(百分比)            |
| voltage_battery                 | 电池电压(0.001V)             |
| current_battery                 | 电池电流(0.01A)              |
| battery_remaining               | 电池容量（百分比）           |



```xml
    <message id="1" name="SYS_STATUS">
      <description>The general system state. If the system is following the MAVLink standard, the system state is mainly defined by three orthogonal states/modes: The system mode, which is either LOCKED (motors shut down and locked), MANUAL (system under RC control), GUIDED (system with autonomous position control, position setpoint controlled manually) or AUTO (system guided by path/waypoint planner). The NAV_MODE defined the current flight state: LIFTOFF (often an open-loop maneuver), LANDING, WAYPOINTS or VECTOR. This represents the internal navigation state machine. The system status shows whether the system is currently active or not and if an emergency occured. During the CRITICAL and EMERGENCY states the MAV is still considered to be active, but should start emergency procedures autonomously. After a failure occured it should first move from active to critical to allow manual intervention and then move to emergency after a certain timeout.</description>
      <field type="uint32_t" name="onboard_control_sensors_present" enum="MAV_SYS_STATUS_SENSOR" display="bitmask" print_format="0x%04x">Bitmask showing which onboard controllers and sensors are present. Value of 0: not present. Value of 1: present. Indices defined by ENUM MAV_SYS_STATUS_SENSOR</field>
      <field type="uint32_t" name="onboard_control_sensors_enabled" enum="MAV_SYS_STATUS_SENSOR" display="bitmask" print_format="0x%04x">Bitmask showing which onboard controllers and sensors are enabled:  Value of 0: not enabled. Value of 1: enabled. Indices defined by ENUM MAV_SYS_STATUS_SENSOR</field>
      <field type="uint32_t" name="onboard_control_sensors_health" enum="MAV_SYS_STATUS_SENSOR" display="bitmask" print_format="0x%04x">Bitmask showing which onboard controllers and sensors are operational or have an error:  Value of 0: not enabled. Value of 1: enabled. Indices defined by ENUM MAV_SYS_STATUS_SENSOR</field>
      <field type="uint16_t" name="load" units="d%">Maximum usage in percent of the mainloop time, (0%: 0, 100%: 1000) should be always below 1000</field>
      <field type="uint16_t" name="voltage_battery" units="mV">Battery voltage, in millivolts (1 = 1 millivolt)</field>
      <field type="int16_t" name="current_battery" units="cA">Battery current, in 10*milliamperes (1 = 10 milliampere), -1: autopilot does not measure the current</field>
      <field type="int8_t" name="battery_remaining" units="%">Remaining battery energy: (0%: 0, 100%: 100), -1: autopilot estimate the remaining battery</field>
      <field type="uint16_t" name="drop_rate_comm" units="c%">Communication drops in percent, (0%: 0, 100%: 10'000), (UART, I2C, SPI, CAN), dropped packets on all links (packets that were corrupted on reception on the MAV)</field>
      <field type="uint16_t" name="errors_comm">Communication errors (UART, I2C, SPI, CAN), dropped packets on all links (packets that were corrupted on reception on the MAV)</field>
      <field type="uint16_t" name="errors_count1">Autopilot-specific errors</field>
      <field type="uint16_t" name="errors_count2">Autopilot-specific errors</field>
      <field type="uint16_t" name="errors_count3">Autopilot-specific errors</field>
      <field type="uint16_t" name="errors_count4">Autopilot-specific errors</field>
    </message>
```

#### #147 BATTERY_STATUS(电池详细信息)

电池id 类型，容量，温度，充电状态等信息

| 关键条目          | 内容说明                 |
| ----------------- | ------------------------ |
| id                | 电池id，用于区分多组电池 |
| temperature       | 电池温度　单位摄氏度     |
| voltages[10]      | 单节电芯电压，单位0.001V |
| current_battery   | 电池电流(0.01A)          |
| battery_remaining | 电池容量（百分比）       |



```xml
    <message id="147" name="BATTERY_STATUS">
      <description>Battery information</description>
      <field type="uint8_t" name="id">Battery ID</field>
      <field type="uint8_t" name="battery_function" enum="MAV_BATTERY_FUNCTION">Function of the battery</field>
      <field type="uint8_t" name="type" enum="MAV_BATTERY_TYPE">Type (chemistry) of the battery</field>
      <field type="int16_t" name="temperature" units="cdegC">Temperature of the battery in centi-degrees celsius. INT16_MAX for unknown temperature.</field>
      <field type="uint16_t[10]" name="voltages" units="mV">Battery voltage of cells, in millivolts (1 = 1 millivolt). Cells above the valid cell count for this battery should have the UINT16_MAX value.</field>
      <field type="int16_t" name="current_battery" units="cA">Battery current, in 10*milliamperes (1 = 10 milliampere), -1: autopilot does not measure the current</field>
      <field type="int32_t" name="current_consumed" units="mAh">Consumed charge, in milliampere hours (1 = 1 mAh), -1: autopilot does not provide mAh consumption estimate</field>
      <field type="int32_t" name="energy_consumed" units="hJ">Consumed energy, in HectoJoules (intergrated U*I*dt)  (1 = 100 Joule), -1: autopilot does not provide energy consumption estimate</field>
      <field type="int8_t" name="battery_remaining" units="%">Remaining battery energy: (0%: 0, 100%: 100), -1: autopilot does not estimate the remaining battery</field>
      <extensions/>
      <field type="int32_t" name="time_remaining" units="s">Remaining battery time, in seconds (1 = 1s = 0% energy left), 0: autopilot does not provide remaining battery time estimate</field>
      <field type="uint8_t" name="charge_state" enum="MAV_BATTERY_CHARGE_STATE">State for extent of discharge, provided by autopilot for warning or external reactions</field>
    </message>
```

#### #24 GPS_RAW_INT(GPS原始数据)

没有经过ekf的位置原始数据

| 关键条目           | 内容说明                                                     |
| ------------------ | ------------------------------------------------------------ |
| fix_type           | 定位解算状态<br />0:无gps信号<br />1:有信号未定位<br />2:2D定位状态<br />3:3D定位（单点定位状态，即没有基站存在时，最高为此解算状态）<br />4:伪距差分定位<br />5:RTK浮点解<br />6:RTK固定解（在此解算状态，RTK位置精度达到使用要求） |
| lat、lon           | WGS84坐标系　经纬度　10E-7                                   |
| alt                | 海拔高度　0.001m                                             |
| eph、epv           | HDOP VDOP　水平、垂直精度因子                                |
| vel                | gps速度，标量无方向　单位m/s                                 |
| satellites_visible | 可观测卫星数量                                               |
| alt_ellipsoid      | WGS84　椭球高度　单位0.001m                                  |



```xml
    <message id="24" name="GPS_RAW_INT">
      <description>The global position, as returned by the Global Positioning System (GPS). This is
                NOT the global position estimate of the system, but rather a RAW sensor value. See message GLOBAL_POSITION for the global position estimate.</description>
      <field type="uint64_t" name="time_usec" units="us">Timestamp (microseconds since UNIX epoch or microseconds since system boot)</field>
      <field type="uint8_t" name="fix_type" enum="GPS_FIX_TYPE">See the GPS_FIX_TYPE enum.</field>
      <field type="int32_t" name="lat" units="degE7">Latitude (WGS84, EGM96 ellipsoid), in degrees * 1E7</field>
      <field type="int32_t" name="lon" units="degE7">Longitude (WGS84, EGM96 ellipsoid), in degrees * 1E7</field>
      <field type="int32_t" name="alt" units="mm">Altitude (AMSL, NOT WGS84), in meters * 1000 (positive for up). Note that virtually all GPS modules provide the AMSL altitude in addition to the WGS84 altitude.</field>
      <field type="uint16_t" name="eph">GPS HDOP horizontal dilution of position (unitless). If unknown, set to: UINT16_MAX</field>
      <field type="uint16_t" name="epv">GPS VDOP vertical dilution of position (unitless). If unknown, set to: UINT16_MAX</field>
      <field type="uint16_t" name="vel" units="cm/s">GPS ground speed (m/s * 100). If unknown, set to: UINT16_MAX</field>
      <field type="uint16_t" name="cog" units="cdeg">Course over ground (NOT heading, but direction of movement) in degrees * 100, 0.0..359.99 degrees. If unknown, set to: UINT16_MAX</field>
      <field type="uint8_t" name="satellites_visible">Number of satellites visible. If unknown, set to 255</field>
      <extensions/>
      <field type="int32_t" name="alt_ellipsoid" units="mm">Altitude (above WGS84, EGM96 ellipsoid), in meters * 1000 (positive for up).</field>
      <field type="uint32_t" name="h_acc" units="mm">Position uncertainty in meters * 1000 (positive for up).</field>
      <field type="uint32_t" name="v_acc" units="mm">Altitude uncertainty in meters * 1000 (positive for up).</field>
      <field type="uint32_t" name="vel_acc" units="mm">Speed uncertainty in meters * 1000 (positive for up).</field>
      <field type="uint32_t" name="hdg_acc" units="degE5">Heading / track uncertainty in degrees * 1e5.</field>
    </message>
```

#### #32 LOCAL_POSITION(无人机相对位置)

飞控实际使用的位置和速度数据，基于ＮＥＤ坐标系，坐标系原点为上电后导航定位首次收敛定位成功的坐标

| 关键条目   | 内容说明                                               |
| ---------- | ------------------------------------------------------ |
| X、Y、Z    | 导航坐标系（NED）下位置　单位m参考点为无人机收敛定位点 |
| VX、VY、VZ | 导航坐标系（NED）下速度 　单位m/s                      |



```xml
    <message id="32" name="LOCAL_POSITION_NED">
      <description>The filtered local position (e.g. fused computer vision and accelerometers). Coordinate frame is right-handed, Z-axis down (aeronautical frame, NED / north-east-down convention)</description>
      <field type="uint32_t" name="time_boot_ms" units="ms">Timestamp (milliseconds since system boot)</field>
      <field type="float" name="x" units="m">X Position</field>
      <field type="float" name="y" units="m">Y Position</field>
      <field type="float" name="z" units="m">Z Position</field>
      <field type="float" name="vx" units="m/s">X Speed</field>
      <field type="float" name="vy" units="m/s">Y Speed</field>
      <field type="float" name="vz" units="m/s">Z Speed</field>
    </message>
```



#### #33 GLOBAL_POSITION(无人机绝对位置)

无人机控制器实际使用的位置和速度数据，基于WGS84

| 关键条目   | 内容说明                             |
| ---------- | ------------------------------------ |
| lat lon    | WGS84坐标系　经纬度　10E-7           |
| alt        | WGS84坐标系　高度（椭球高）0.001m    |
| vx、vy、vz | 速度，WGS坐标系下速度，近似NED系方向 |
| hdg        | 无人机航向，基本不使用               |



```xml
    <message id="33" name="GLOBAL_POSITION_INT">
      <description>The filtered global position (e.g. fused GPS and accelerometers). The position is in GPS-frame (right-handed, Z-up). It
               is designed as scaled integer message since the resolution of float is not sufficient.</description>
      <field type="uint32_t" name="time_boot_ms" units="ms">Timestamp (milliseconds since system boot)</field>
      <field type="int32_t" name="lat" units="degE7">Latitude, expressed as degrees * 1E7</field>
      <field type="int32_t" name="lon" units="degE7">Longitude, expressed as degrees * 1E7</field>
      <field type="int32_t" name="alt" units="mm">Altitude in meters, expressed as * 1000 (millimeters), AMSL (not WGS84 - note that virtually all GPS modules provide the AMSL as well)</field>
      <field type="int32_t" name="relative_alt" units="mm">Altitude above ground in meters, expressed as * 1000 (millimeters)</field>
      <field type="int16_t" name="vx" units="cm/s">Ground X Speed (Latitude, positive north), expressed as m/s * 100</field>
      <field type="int16_t" name="vy" units="cm/s">Ground Y Speed (Longitude, positive east), expressed as m/s * 100</field>
      <field type="int16_t" name="vz" units="cm/s">Ground Z Speed (Altitude, positive down), expressed as m/s * 100</field>
      <field type="uint16_t" name="hdg" units="cdeg">Vehicle heading (yaw angle) in degrees * 100, 0.0..359.99 degrees. If unknown, set to: UINT16_MAX</field>
    </message>
```



# 飞控指令消息帧说明

### #75 COMMAND_INT 

### #76 COMMAND_LONG

指令可分为整形和浮点型两条消息，均可使用，赋值时需要注意即可，整形消息赋值时需将浮点型转换为保证最小精度的整形数。

##### 

```xml
    <message id="75" name="COMMAND_INT">
      <description>Message encoding a command with parameters as scaled integers. Scaling depends on the actual command value.</description>
      <field type="uint8_t" name="target_system">System ID</field>
      <field type="uint8_t" name="target_component">Component ID</field>
      <field type="uint8_t" name="frame" enum="MAV_FRAME">The coordinate system of the COMMAND, as defined by MAV_FRAME enum</field>
      <field type="uint16_t" name="command" enum="MAV_CMD">The scheduled action for the mission item, as defined by MAV_CMD enum</field>
      <field type="uint8_t" name="current">false:0, true:1</field>
      <field type="uint8_t" name="autocontinue">autocontinue to next wp</field>
      <field type="float" name="param1">PARAM1, see MAV_CMD enum</field>
      <field type="float" name="param2">PARAM2, see MAV_CMD enum</field>
      <field type="float" name="param3">PARAM3, see MAV_CMD enum</field>
      <field type="float" name="param4">PARAM4, see MAV_CMD enum</field>
      <field type="int32_t" name="x">PARAM5 / local: x position in meters * 1e4, global: latitude in degrees * 10^7</field>
      <field type="int32_t" name="y">PARAM6 / local: y position in meters * 1e4, global: longitude in degrees * 10^7</field>
      <field type="float" name="z">PARAM7 / z position: global: altitude in meters (relative or absolute, depending on frame.</field>
    </message>
```

以下通过设置模式举例说明，

#### #176 MAV_CMD_DO_SET_MODE(设置飞行模式)

```xml
      <entry value="176" name="MAV_CMD_DO_SET_MODE">
        <description>Set system mode.</description>
        <param index="1">Mode, as defined by ENUM MAV_MODE</param>
        <param index="2">Custom mode - this is system specific, please refer to the individual autopilot specifications for details.</param>
        <param index="3">Custom sub mode - this is system specific, please refer to the individual autopilot specifications for details.</param>
        <param index="4">Empty</param>
        <param index="5">Empty</param>
        <param index="6">Empty</param>
        <param index="7">Empty</param>
      </entry>
```

使用mavlink　message id="75"或　message id="76"，消息帧发送　MAV_CMD = MAV_CMD_DO_SET_MODE的指令进行模式切换，下表为切换详细举例,mavlink发送消息只需填充对应参数2(custorm_mode)即可。

飞控端会将mavlink发送的custom_mode解析成对应的base_mode ,main_mode,sub_mode执行切换逻辑（地面站对接工作了解此过程即可）。

|                       |              | base\_mode | custom\_main\_mode | custom\_sub\_mode |
| --------------------- | ------------ | ---------- | ------------------ | ----------------- |
|                       |              | param1     | param2             | param3            |
|                       | custom\_mode | base\_mode | main\_mode         | sub\_mode         |
| 手动                  | 65536        | 1          | 1                  | 0                 |
| 自稳                  | 458752       | 1          | 7                  | 0                 |
| 特技（暂时不用）      | 327680       | 1          | 5                  | 0                 |
| rattitude（暂时不用） | 524288       | 1          | 8                  | 0                 |
| 定高                  | 131072       | 1          | 2                  | 0                 |
| 机载电脑              | 393216       | 1          | 6                  | 0                 |
| 定点                  | 196608       | 1          | 3                  | 0                 |
| 悬停                  | 50593792     | 1          | 4                  | 3                 |
| 任务模式（航线模式）  | 67371008     | 1          | 4                  | 4                 |
| 返航模式              | 84148224     | 1          | 4                  | 5                 |
| 跟随模式（暂时不用）  | 134479872    | 1          | 4                  | 8                 |

**mavlink标准对切换模式枚举定义**

```xml
enum PX4_CUSTOM_MAIN_MODE {
PX4_CUSTOM_MAIN_MODE_MANUAL = 1,
PX4_CUSTOM_MAIN_MODE_ALTCTL,
PX4_CUSTOM_MAIN_MODE_POSCTL,
PX4_CUSTOM_MAIN_MODE_AUTO,
PX4_CUSTOM_MAIN_MODE_ACRO,
PX4_CUSTOM_MAIN_MODE_OFFBOARD,
PX4_CUSTOM_MAIN_MODE_STABILIZED,
PX4_CUSTOM_MAIN_MODE_RATTITUDE,
PX4_CUSTOM_MAIN_MODE_SIMPLE /* unused, but reserved for future use */
};


enum PX4_CUSTOM_SUB_MODE_AUTO {
PX4_CUSTOM_SUB_MODE_AUTO_READY = 1,
PX4_CUSTOM_SUB_MODE_AUTO_TAKEOFF,
PX4_CUSTOM_SUB_MODE_AUTO_LOITER,
PX4_CUSTOM_SUB_MODE_AUTO_MISSION,
PX4_CUSTOM_SUB_MODE_AUTO_RTL,
PX4_CUSTOM_SUB_MODE_AUTO_LAND,
PX4_CUSTOM_SUB_MODE_AUTO_RTGS,
PX4_CUSTOM_SUB_MODE_AUTO_FOLLOW_TARGET,
PX4_CUSTOM_SUB_MODE_AUTO_PRECLAND
};
```

#### #22 MAV_CMD_NAV_TAKEOFF(起飞)

通常起飞时只会指定目标起飞高度，其余未使用字段赋值为NAN即可（NAN不等于0）

| 关键条目 | 内容说明                                              |
| -------- | ----------------------------------------------------- |
| param4   | 目标起飞航向，一般起飞保持当前航向此参数赋值为NAN即可 |
| param５  | 目标纬度                                              |
| param6   | 目标经度                                              |
| param7   | 目标高度                                              |



```xml
      <entry value="22" name="MAV_CMD_NAV_TAKEOFF" hasLocation="true" isDestination="true">
        <description>Takeoff from ground / hand. Vehicles that support multiple takeoff modes (e.g. VTOL quadplane) should take off using the currently configured mode.</description>
        <param index="1" label="Pitch" units="deg">Minimum pitch (if airspeed sensor present), desired pitch without sensor</param>
        <param index="2">Empty</param>
        <param index="3">Empty</param>
        <param index="4" label="Yaw" units="deg">Yaw angle (if magnetometer present), ignored without magnetometer. NaN to use the current system yaw heading mode (e.g. yaw towards next waypoint, yaw to home, etc.).</param>
        <param index="5" label="Latitude">Latitude</param>
        <param index="6" label="Longitude">Longitude</param>
        <param index="7" label="Altitude" units="m">Altitude</param>
      </entry>
```





# 吊舱消息帧说明（UAT新增）

### mav设备号

|      | 吊仓设备号                              | 地址                    | 总线                    | 总线类型                |
| ---- | --------------------------------------- | ----------------------- | ----------------------- | ----------------------- |
| 长度 | devtype （8bit）                        | address （8bit）        | bus（5bit）             | bustype （3bit）        |
| 说明 | 设备号区分吊仓<br />参考如下devtype表格 | 地面站可忽略，等于0即可 | 地面站可忽略，等于2即可 | 地面站可忽略，等于2即可 |

#### devtype

| 设备名          | 吊仓设备号 | MAV设备号 |
| --------------- | ---------- | --------- |
| A30TR（三光）   | 51         | 3342355   |
| ZT40 （双光）   | 52         | 3407891   |
| A10T（双光）    | 53         | 3473427   |
| ZT30  (四光)    | 54         | 3538963   |
| GL60P（探照灯） | 60         | 3932179   |
| TH4C (抛投)     | 61         | 3997715   |



### 地面站->吊舱透传

#### #180 UAT_MAV2UAVCAN

### 吊舱->地面站透传

#### #181 UAT_UAVCAN2MAV



| 关键条目  | 内容说明           |
| --------- | ------------------ |
| device_id | 用于标识目标设备   |
| valid_len | 数组中有效数据长度 |
| buf[64]   | 数据               |



```xml
    <message id="180" name="UAT_MAV2UAVCAN">
    <description>GCS mavlink to UAVCAN</description>
		<field type="uint32_t[4]" name="device_id">target payload id</field>
		<field type="uint8_t"     name="valid_len">valid length of buf</field>
    <field type="uint8_t[64]" name="buf">buf</field>
    </message>

    <message id="181" name="UAT_UAVCAN2MAV">
    <description>GCS mavlink to UAVCAN</description>
		<field type="uint32_t"    name="device_id" >payload id</field>
		<field type="uint8_t"     name="valid_len">valid length of buf</field>
    <field type="uint8_t[64]" name="buf">buf</field>
    </message>
```



### 吊舱状态反馈

#### #184 UAT_MOUNT_STATUS

| 关键条目   | 内容说明                       |
| ---------- | ------------------------------ |
| pitch      | 吊舱实时俯仰角度               |
| yaw        | 吊舱实时偏航角度               |
| mount_mode | 吊舱模式　参考　UAT_MOUNT_MODE |



```xml
    <message id="184" name="UAT_MOUNT_STATUS">
      <description> send mount status in fix frequency</description>
      <field type="uint32_t" name="device_id">payload id</field>
      <field type="int16_t" name="pitch">Empty </field>
      <field type="int16_t" name="roll">Empty </field>
      <field type="int16_t" name="yaw">Empty </field>
      <field type="uint8_t" name="mount_mode">reference enum UAT_MOUNT_MODE </field>
    </message>

    <enum name="UAT_MOUNT_MODE">
      <description>mount command type and description</description>
      <entry value="1" name="MODE_FIX_YAW">
        <description> fix gimbal absolute yaw</description>
      </entry>
      <entry value="2" name="MODE_FOLLOW_YAW">
        <description>gimbal yaw follow with vehicle</description>
      </entry>
    </enum>
```

### 相机状态反馈

#### #193 UAT_CAMERA_STATUS

| 关键条目           | 内容说明                                                     |
| ------------------ | ------------------------------------------------------------ |
| visible_state      | 可见光相机状态 bit[0]:enable/disable                         |
| ir_state           | 红外相机状态bit[0]:enable/disable bit[1:7] 色板类型 参考枚举IR_PALETTES |
| laser_state        | 激光器状态 bit[0]:enable/disable                             |
| visible_zoom       | 可见光变焦倍数 当前倍数*10                                   |
| ir_zoom            | 红外变焦倍数 当前倍数*10                                     |
| laser_distance     | 激光测距结果 单位m                                           |
| camera_state       | 相机状态  bit[0]:录像状态标识 视频流组合类型 bit[1:3]  参考枚举STREAM_TYPE |
| target_lon_deg_1e7 | 目标纬度                                                     |
| target_lat_deg_1e7 | 目标经度                                                     |



```xml
    <message id="193" name="UAT_CAMERA_STATUS">
      <description>camera status to gcs </description>
      <field type="uint8_t" name="visible_state">bit[0]:output enable/disable </field>
      <field type="uint8_t" name="ir_state">bit[0]:output enable/disable bit[1:7]:enum IR_PALETTES</field>
      <field type="uint8_t" name="laser_state">bit[0]:output enable/disable </field>
      <field type="uint16_t" name="visible_zoom">visible zoom number * 10 </field>
      <field type="uint16_t" name="ir_zoom">ir zoom number * 10 </field>
      <field type="uint16_t" name="laser_distance">distance unit:m </field>
       <field type="uint8_t" name="camera_state">bit[0]:recording bit[1:3] stream_type </field>
    </message>

    <enum name="IR_PALETTES">
      <description>Colour Palettes of ir camera</description>
      <entry value="0" name="IR_IRON">
        <description>empty</description>
      </entry>
      <entry value="1" name="IR_BLACK">
        <description>empty</description>
      </entry>
      <entry value="2" name="IR_WRITE">
        <description>empty</description>
      </entry>
      <entry value="3" name="IR_GREY">
        <description>empty</description>
      </entry>
      <entry value="4" name="IR_RAINBOW">
        <description>empty</description>
      </entry>
      <entry value="5" name="IR_SEPIA">
        <description>empty</description>
      </entry>
      <entry value="6" name="IR_NIGHT">
        <description>empty</description>
      </entry>
      <entry value="7" name="IR_AURORA">
        <description>empty</description>
      </entry>
      <entry value="8" name="IR_REDHOT">
        <description>empty</description>
      </entry>
      <entry value="9" name="IR_JUNGLE">
        <description>empty</description>
      </entry>
      <entry value="10" name="IR_MEDICAL">
        <description>empty</description>
      </entry>
      <entry value="11" name="IR_GLORY">
        <description>empty</description>
      </entry>
    </enum> 
    <enum name="STREAM_TYPE">
      <description>mount command type and description</description>
      <entry value="0" name="STREAM_TYPE_VISIBLE_ONLY">
        <description>empty</description>
      </entry>
      <entry value="1" name="STREAM_TYPE_IR_ONLY">
        <description>empty</description>
      </entry>
      <entry value="2" name="STREAM_TYPE_IR_IN_VISIBLE">
        <description>empty</description>
      </entry>
      <entry value="3" name="STREAM_TYPE_VISIBLE_IN_IR">
        <description>empty</description>
      </entry>
      <entry value="4" name="STREAM_TYPE_VISIBLE_WITH_IR">
        <description>empty</description>
      </entry>
    </enum>
```





### 吊舱识别反馈

#### #185 UAT_RECOGNIZE_STATUS

当有目标识别时，周期发送（每个目标不低于1hz发送）

识别目标为n时，此消息发送周期为nhz,所有目标周期轮循。



| 关键条目                                                     | 内容说明         |
| ------------------------------------------------------------ | ---------------- |
| target_id                                                    | 识别目标id       |
| rec_type                                                     | 识别目标类型     |
| rec_confidence                                               | 识别目标置信度   |
| rectangle_x1<br />rectangle_y1<br />rectangle_x2<br />rectangle_y2 | 识别选框像素坐标 |



```xml
    <message id="185" name="UAT_RECOGNIZE_STATUS">
      <description> recognize</description>
      <field type="uint32_t" name="device_id" >payload id</field>
      <field type="uint8_t"  name="target_id"> </field>
      <field type="uint8_t"  name="rec_type"> </field>
      <field type="float"    name="rec_confidence"> </field>
      <field type="float"    name="rectangle_x1">empty </field>
      <field type="float"    name="rectangle_y1">empty </field>
      <field type="float"    name="rectangle_x2">empty </field>
      <field type="float"    name="rectangle_y2">empty </field>
    </message>
```



### 吊舱识别反馈

#### #186 UAT_TRACK_STATUS

当处于追踪状态时，周期发送，5hz，

| 关键条目                                                     | 内容说明                               |
| ------------------------------------------------------------ | -------------------------------------- |
| target_id                                                    | 识别目标id（如果是识别状态）           |
| track_state                                                  | 追踪状态，参考AITRACK_STATE            |
| rec_type                                                     | 追踪目标的识别类型（如果是识别状态）   |
| rec_confidence                                               | 追踪目标的识别置信度（如果是识别状态） |
| rectangle_x1<br />rectangle_y1<br />rectangle_x2<br />rectangle_y2 | 识别选框像素坐标                       |
| latitude<br />longitude<br />alt                             | 目标绝对位置　精度厘米                 |



```xml
    <message id="186" name="UAT_TRACK_STATUS">
      <description> recognize and track state</description>
      <field type="uint32_t" name="device_id" >payload id</field>
      <field type="uint8_t"  name="target_id"> </field>
      <field type="uint8_t"  name="track_state"> enum AITRACK_STATE </field>
      <field type="uint8_t"  name="rec_type"> </field>
      <field type="float"    name="rec_confidence"> </field>
      <field type="float"    name="rectangle_x1">empty </field>
      <field type="float"    name="rectangle_y1">empty </field>
      <field type="float"    name="rectangle_x2">empty </field>
      <field type="float"    name="rectangle_y2">empty </field>
      <field type="int32_t"  name="latitude">latitude in degrees * 10^7 </field>
      <field type="int32_t"  name="longitude">longitude in degrees * 10^7 </field>
      <field type="int16_t"  name="alt">alt meter * 10^2</field>
 
        
    <enum name="AITRACK_STATE">
      <description>mount command type and description</description>
      <entry value="0" name="AITRACK_STATE_IDLE">
        <description>empty</description>
      </entry>
      <entry value="1" name="AITRACK_STATE_SEARCH">
        <description>empty</description>
      </entry>
      <entry value="2" name="AITRACK_STATE_TRACKING">
        <description>empty</description>
      </entry>
      <entry value="3" name="AITRACK_STATE_LOST">
        <description>empty</description>
      </entry>
    </enum>
```

## 吊舱指令帧

#### #182 UAT_MOUNT_CONTROL

#### #183 UAT_MOUNT_CONTROL_ACK

```xml
    <message id="182" name="UAT_MOUNT_CONTROL">
      <description>UAT_MOUNT_CONTROL</description>
      <field type="uint32_t" name="device_id" >payload id</field>
      <field type="uint16_t" name="command"> </field>
      <field type="int32_t"  name="param1"> </field>
      <field type="int32_t"  name="param2"> </field>
      <field type="int32_t"  name="param3"> </field>
      <field type="float"    name="param4"> </field>
      <field type="float"    name="param5"> </field>
      <field type="float"    name="param6"> </field>
    </message>
```



只有部分需要控制响应的指令使用以下ACK

例如指点测温等

```xml
    <message id="183" name="UAT_MOUNT_CONTROL_ACK">
      <description>UAT_MOUNT_CONTROL_ACK</description>
      <field type="uint32_t" name="device_id" >payload id</field>
      <field type="uint16_t" name="command" enum="UAT_MOUNT_CMD">Empty </field>
      <field type="int32_t"  name="param1">Empty </field>
      <field type="int32_t"  name="param2">Empty </field>
      <field type="int32_t"  name="param3">Empty </field>
      <field type="float"    name="param4">Empty </field>
      <field type="float"    name="param5">Empty </field>
      <field type="float"    name="param6">Empty </field>
    </message>
```



| 关键条目  | 内容说明                                                     |
| --------- | ------------------------------------------------------------ |
| device_id | 用于标识目标设备                                             |
| command   | 用于标识指令类型                                             |
| param     | param1--param3为整形数据，param4--param6为浮点型数据，具体参考对应指令说明 |





### 吊舱控制-ORIGIN

#### #205 MAV_CMD_DO_MOUNT_CONTROL

| 关键条目 | 内容说明                                      |
| -------- | --------------------------------------------- |
| Pitch    | 云台俯仰角度控制　等效于#2 CTL_MOUNT_ATTITUDE |
| Yaw      | 云台航向角度控制　等效于#2 CTL_MOUNT_ATTITUDE |
| Mode     | 吊舱模式　#1 SET_MOUNT_MODE                   |



```xml
      <entry value="205" name="MAV_CMD_DO_MOUNT_CONTROL" hasLocation="false" isDestination="false">
        <deprecated since="2020-01" replaced_by="MAV_CMD_DO_GIMBAL_MANAGER_PITCHYAW">This message is ambiguous and inconsistent. It has been superseded by MAV_CMD_DO_GIMBAL_MANAGER_PITCHYAW and MAV_CMD_DO_SET_ROI_*. The message can still be used to communicate with legacy gimbals implementing it.</deprecated>
        <description>Mission command to control a camera or antenna mount</description>
        <param index="1" label="Pitch">pitch depending on mount mode (degrees or degrees/second depending on pitch input).</param>
        <param index="2" label="Roll">roll depending on mount mode (degrees or degrees/second depending on roll input).</param>
        <param index="3" label="Yaw">yaw depending on mount mode (degrees or degrees/second depending on yaw input).</param>
        <param index="4" label="Altitude" units="m">altitude depending on mount mode.</param>
        <param index="5" label="Latitude">latitude, set if appropriate mount mode.</param>
        <param index="6" label="Longitude">longitude, set if appropriate mount mode.</param>
        <param index="7" label="Mode" enum="MAV_MOUNT_MODE">Mount mode.</param>
      </entry>
```

#### #203 MAV_CMD_DO_DIGICAM_CONTROL

| 关键条目      | 内容说明                             |
| ------------- | ------------------------------------ |
| Shoot Command | 触发拍照　等效于#4 CAPTURE_CONTROL   |
| Zoom Absolute | 变焦控制　位置　等效于#6 CAMERA_ZOOM |
| Zoom Relative | 变焦控制　增量　等效于#6 CAMERA_ZOOM |



### 云台工作模式控制 

#### #1 SET_MOUNT_MODE

| 关键条目 | 内容说明        |
| -------- | --------------- |
| mode     | 1: 锁头　2:跟随 |

#### 

```xml
      <entry value="1" name="SET_MOUNT_MODE">
        <description>set mount mode</description>
        <param index="1" label="mode" enum="UAT_MOUNT_MODE">Empty</param>
        <param index="2" label="param2">Empty</param>
        <param index="3" label="param3">Empty</param>
        <param index="4" label="param4">Empty</param>
        <param index="5" label="param5">Empty</param>
        <param index="6" label="param6">Empty</param>
        <param index="7" label="param7">Empty</param>
      </entry>


    <enum name="UAT_MOUNT_MODE">
      <description>mount command type and description</description>
      <entry value="1" name="MODE_FIX_YAW">
        <description> fix gimbal absolute yaw</description>
      </entry>
      <entry value="2" name="MODE_FOLLOW_YAW">
        <description>gimbal yaw follow with vehicle</description>
      </entry>
    </enum>
```



### 角度控制

#### #2 CTL_MOUNT_ATTITUDE

| 关键条目   | 内容说明                       |
| ---------- | ------------------------------ |
| pitch　yaw | 目标角度　单位degrees 精度0.01 |

#### 

```xml
      <entry value="2" name="CTL_MOUNT_ATTITUDE">
        <description>mount attitude control</description>
        <param index="1" label="pitch">degrees * 10^2 </param>
        <param index="2" label="yaw">degrees * 10^2</param>
        <param index="3" label="param3">Empty</param>
        <param index="4" label="param4">Empty</param>
        <param index="5" label="param5">Empty</param>
        <param index="6" label="param6">Empty</param>
        <param index="7" label="param7">Empty</param>
      </entry>
```



### 角速度控制

#### #3 CTL_MOUNT_RATE

有外部输出时需持续发送 频率5hz

| 关键条目   | 内容说明                               |
| ---------- | -------------------------------------- |
| pitch　yaw | 目标角速度　最大为10  正负区分运动方向 |

```xml
      <entry value="3" name="CTL_MOUNT_RATE">
        <description>mount angle speed control </description>
        <param index="1" label="pitch" minValue="-10" maxValue="10">scale with control input</param>
        <param index="2" label="yaw" minValue="-10" maxValue="10">scale with control input</param>
        <param index="3" label="param3">Empty</param>
        <param index="4" label="param4">Empty</param>
        <param index="5" label="param5">Empty</param>
        <param index="6" label="param6">Empty</param>
        <param index="7" label="param7">Empty</param>
      </entry>
```



### 拍照控制

#### #4 CAPTURE_CONTROL



```xml
      <entry value="4" name="CAPTURE_CONTROL">
        <description>set mount mode</description>
        <param index="1" label="enable">Empty</param>
        <param index="2" label="param2">Empty</param>
        <param index="3" label="param3">Empty</param>
        <param index="4" label="param4">Empty</param>
        <param index="5" label="param5">Empty</param>
        <param index="6" label="param6">Empty</param>
        <param index="7" label="param7">Empty</param>
      </entry>
```



### 录像控制

#### #5 VEDIO_CONTROL

```xml
      <entry value="5" name="VEDIO_CONTROL">
        <description>set mount mode</description>
        <param index="1" label="enable">Empty</param>
        <param index="2" label="param2">Empty</param>
        <param index="3" label="param3">Empty</param>
        <param index="4" label="param4">Empty</param>
        <param index="5" label="param5">Empty</param>
        <param index="6" label="param6">Empty</param>
        <param index="7" label="param7">Empty</param>
      </entry>
```



### 变焦控制

#### #6 CAMERA_ZOOM



| 关键条目 | 内容说明     |
| -------- | ------------ |
| zoom_num | 指定变焦倍数 |



```xml
      <entry value="6" name="CAMERA_ZOOM">
        <description> camera zoom control</description>
        <param index="1" label="zoom_num">0--40 * 10</param>
        <param index="2" label="param2">Empty</param>
        <param index="3" label="param3">Empty</param>
        <param index="4" label="param4">Empty</param>
        <param index="5" label="param5">Empty</param>
        <param index="6" label="param6">Empty</param>
        <param index="7" label="param7">Empty</param>
      </entry>  
```



### 画面及色板切换

#### #7 IMAGE_SWITCH

| 关键条目       | 内容说明                                         |
| -------------- | ------------------------------------------------ |
| visible_enable | bit[0]:可见光输出使能　bit[1]:标识可见光为主画面 |
| ir_enable      | bit[0]:红外输出使能　　bit[1]:标识红外为主画面   |
| ir_type        | 红外色板类型　红热　白热　黑热等                 |



```xml
      <entry value="7" name="IMAGE_SWITCH">
        <description>switch ir or visible image</description>
        <param index="1" label="visible_enable">bit[0]:output enable/disable</param>
        <param index="2" label="ir_enable">bit[0]:output enable/disable bit[1:7]:ir_type</param>
        <param index="3" label="stream_type">reference enum STREAM_TYPE</param>
        <param index="4" label="param4">Empty</param>
        <param index="5" label="param5">Empty</param>
        <param index="6" label="param6">Empty</param>
        <param index="7" label="param7">Empty</param>
      </entry>
```



### 指点控制

#### #8 CONTROL_POINT



| 关键条目 | 内容说明                                                     |
| -------- | ------------------------------------------------------------ |
| pix_x    | 像素坐标x，取值范围缩放为-1~1,画幅水平为x 右为正             |
| pix_y    | 像素坐标y，取值范围缩放为-1~1,画幅垂直y 上为正               |
| mode     | 指点控制模式　参考取值CTL_POINT_MODE　例如指点移动　指点测温　指点追踪等 |



```xml
      <entry value="8" name="CONTROL_POINT">
        <description>point_control</description>
        <param index="1" label="mode" enum="CTL_POINT_MODE">Empty</param>
        <param index="2" label="param2">Empty</param>
        <param index="3" label="param3">Empty</param>
        <param index="4" label="pix_x" minValue="-1" maxValue="1">horizontal direction</param>
        <param index="5" label="pix_y" minValue="-1" maxValue="1">vertical direction</param>
        <param index="6" label="param6">Empty</param>
      </entry>

    <enum name="CTL_POINT_MODE">
      <description>mount command type and description</description>
      <entry value="1" name="CTL_POINT_MODE_MOVE">
        <description>empty</description>
      </entry>
      <entry value="2" name="CTL_POINT_MODE_FOCUS">
        <description>empty</description>
      </entry>
      <entry value="3" name="CTL_POINT_MODE_TRACKING">
        <description>empty</description>
      </entry>
      <entry value="4" name="CTL_POINT_MODE_GET_TEMPERATURE">
        <description>empty</description>
         <param index="1" label="temperature">return from UAT_MOUNT_CONTROL_ACK</param>
      </entry>
    </enum>
```



### 追踪控制

#### #9 TRACK_CONTROL

| 关键条目                                                     | 内容说明                                                     |
| ------------------------------------------------------------ | ------------------------------------------------------------ |
| track                                                        | bit[0]:追踪功能开启、关闭　bit[1]:标识是否根据id追踪　bit[2:7]:目标id |
| recognition                                                  | 按位标识使能识别类型　bit[0]:人　bit[1]:车　0x00 全部关闭　0xff全部开启 |
| rectangle_x1<br />rectangle_y1<br />rectangle_x2<br />rectangle_y2 | 追踪选框左上角和右下角像素坐标点，缩放至-1-1,画幅中间为坐标原点 |
| track_source                                                 | 标识追踪源，可见光或者红外　默认可见光                       |



```xml
      <entry value="9" name="TRACK_CONTROL">
        <description>track control</description>
        <param index="1" label="track">bit[0]:track function enable/disable bit[1]:valid of target id bit[2:7] target id</param>
        <param index="2" label="recognition">bit[0]:recognize function enable/disable; bit[1:7]:witch type need to recognize</param>
        <param index="3" label="track_source">empty</param>
        <param index="4" label="rectangle_x1" minValue="-1" maxValue="1">left-up point of recognize rectangle</param>
        <param index="5" label="rectangle_y1" minValue="-1" maxValue="1">left-up point of recognize rectangle</param>
        <param index="6" label="rectangle_x2" minValue="-1" maxValue="1">right-down point of recognize rectangle</param>
        <param index="7" label="rectangle_y2" minValue="-1" maxValue="1">right-down point of recognize rectangle</param>
      </entry> 
```

### 变焦控制

#### #10 CAMERA_ZOOM_RATE



| 关键条目  | 内容说明                                           |
| --------- | -------------------------------------------------- |
| zoom_rate | 变焦速度控制，取值为-10~10，-10-10对应最大变化速度 |



```xml
      <entry value="6" name="CAMERA_ZOOM">
        <description> camera zoom control</description>
        <param index="1" label="zoom_rate">-10~10</param>
        <param index="2" label="param2">0--40</param>
        <param index="3" label="param3">Empty</param>
        <param index="4" label="param4">Empty</param>
        <param index="5" label="param5">Empty</param>
        <param index="6" label="param6">Empty</param>
        <param index="7" label="param7">Empty</param>
      </entry>  
```





## 内部通用指令帧说明

### #189 UAT_COMMON_CONTROL

用于内部定义功能指令控制交互

```XML
    <message id="189" name="UAT_COMMON_CONTROL">
      <description>UAT_COMMON_CONTROL</description>
      <field type="uint32_t" name="device_id">payload id</field>
      <field type="uint16_t" name="command" enum="UAT_COMMON_CMD">Empty </field>
      <field type="int32_t" name="param1">Empty </field>
      <field type="int32_t" name="param2">Empty </field>
      <field type="int32_t" name="param3">Empty </field>
      <field type="float" name="param4">Empty </field>
      <field type="float" name="param5">Empty </field>
      <field type="float" name="param6">Empty </field>
      <field type="float" name="param7">Empty </field>
    </message>
```

#### 



#### #7 GET_PERIPHERAL_VERSION 版本获取指令

| 关键条目    | 内容说明     |
| ----------- | ------------ |
| device_type | 目标设备类型 |
| device_id   | 目标设备id   |
|             |              |
|             |              |



#### #16 ALT_CMD_CTL 隧道识别控制指令

| 关键条目 | 内容说明                            |
| -------- | ----------------------------------- |
| sub_cmd  | 1：停止指令，是被程序组进入IDLE状态 |



**响应消息**

导航、视觉底板、电池、电调目前设备类型与航电内uavcan节点id使用统一序号，电调类型id依次递增。

uid为唯一设备id，与设备硬件绑定不可修改，如硬件节点设备支持此功能则同步上传。不强制使用。

```xml
    <message id="229" name="UAT_PERIPHERAL_VERSION">
      <description></description>
      <field type="uint32_t" name="device_type"></field>
      <field type="uint32_t" name="device_id"></field>
      <field type="uint32_t" name="firmware_version"></field>
      <field type="uint32_t" name="firmware_git_hash"></field>
      <field type="uint32_t" name="hardware_version"></field>
      <field type="uint8_t[18]" name="uid">Unique device ID by hardware</field>
    </message>
    <!-- 
UA_NODEID_AC          (7) 0x07
UA_NODEID_GNSS        (11)0x0B
UA_BATTERY_LEFT       (20)0X14
UA_BATTERY_RIGHT      (21)0X15
UA_VBASEBOARD	        (25)0X19
UA_ESC_n                  0xFn

32bit version 使用说明
				major = (version >> (8 * 3)) & 0xFF;
				minor = (version >> (8 * 2)) & 0xFF;
				patch = (version >> (8 * 1)) & 0xFF;
				type = (version >> (8 * 0)) & 0xFF;
type用于标识release或者debug版本区分
例如release v3.2.27对应字段关系
major = 3
minor = 2
patch = 27
type = 0xff
version = 0x03031BFF


 -->
```



## 通用状态反馈

针对枚举类型描述

TYPE_LIGHT

| 关键条目 | 内容说明    |                                                              |
| -------- | ----------- | ------------------------------------------------------------ |
| param1   | state       | 探照灯类型：<br />param1(bitmask状态)<br />bit0:开关状态<br />bit1:闪烁状态<br />bit[2:3]:闪烁类型 |
| param2   | brightness  | 亮度百分比                                                   |
| param4   | temp_light  | 灯温度                                                       |
| param5   | temp_camera | 镜头温度                                                     |

```xml
  
   <message id="195" name="UAT_COMMON_STATUS">
      <description>UAT_COMMON_STATUS</description>
      <field type="uint32_t" name="device_id">payload id</field>
      <field type="uint16_t" name="type" enum="UAT_STATUS_TYPE">Empty </field>
      <field type="int32_t" name="param1">Empty </field>
      <field type="int32_t" name="param2">Empty </field>
      <field type="int32_t" name="param3">Empty </field>
      <field type="float" name="param4">Empty </field>
      <field type="float" name="param5">Empty </field>
      <field type="float" name="param6">Empty </field>
      <field type="float" name="param7">Empty </field>
    </message>
```



#### 机载电脑升级指令

##### #9 OFFBOARD_UPGRADE

使能机载计算机进入升级准备状态

```xml
      <entry value="9" name="OFFBOARD_UPGRADE">
        <description>force nx recover mode </description>
        <param index="1" label="param1">type</param>
        <param index="2" label="param2">Empty</param>
        <param index="3" label="param3">Empty</param>
        <param index="4" label="param4">Empty</param>
        <param index="5" label="param5">Empty</param>
        <param index="6" label="param6">Empty</param>
        <param index="7" label="param7">Empty</param>
      </entry>
```





# 断点续飞相关消息交互

### 任务断点反馈帧AC->GCS

##### #191 UAT_BREAKPOINT_RECORD

任务模式下中断或返航，1hz周期发送该消息至地面站，直至地面站回复IDENTIFY_BREAKPOINT指令，确认收到并记录断点后停止发送。

```xml
    <message id="191" name="UAT_BREAKPOINT_RECORD">
      <description>record mission break point send to gcs during the return process if the task has not been completed,until receive IDENTIFY_BREAKPOINT </description>
      <field type="int32_t" name="breakpoint_lat">latitude in degrees * 10^7 </field>
      <field type="int32_t" name="breakpoint_lon">longitude in degrees * 10^7 </field>
      <field type="int16_t" name="breakpoint_alt">alt meter * 10^2</field>
      <field type="uint16_t" name="mission_index"> </field>
      <field type="int16_t" name="reserve1"></field>
      <field type="int16_t" name="reserve2"></field>
      <field type="int16_t" name="reserve3"></field>
    </message>
```



### 确认指令 GCS->AC

##### #8 IDENTIFY_BREAKPOINT

```xml
      <entry value="8" name="IDENTIFY_BREAKPOINT">
        <description>from gcs to vehicle,identify get breakpoint  </description>
        <param index="1" label="param1">type</param>
        <param index="2" label="param2">Empty</param>
        <param index="3" label="param3">Empty</param>
        <param index="4" label="param4">Empty</param>
        <param index="5" label="param5">Empty</param>
        <param index="6" label="param6">Empty</param>
        <param index="7" label="param7">Empty</param>
      </entry>
```







# 电池相关

##### #196 UAT_BATTERY_STATUS



| 关键条目          | 内容说明                                                     |
| ----------------- | ------------------------------------------------------------ |
| state             | 电池状态位， UAT_BATTERY_STATE为掩码枚举<br />STATE_POWER:放电状态标识，true:主mos打开<br />STATE_PRE_ON:预放保持状态标识，true:预放开启，当前状态仅支持航电系统工作，动力系统无法工作<br />STATE_CHARGE：充电状态标识 true:充电中 |
| health            | 健康度百分比                                                 |
| battery_remaining | 剩余电量百分比                                               |
| time_remaining    | 剩余飞行时间                                                 |
| voltages[14]      | 单芯电压，目前12s                                            |
| cycle_count       | 电池循环次数                                                 |

```xml
    
     <enum name="UAT_BATTERY_STATE">
      <description>Bitmask of battery state  </description>
      <entry value="0" name="STATE_POWER">
        <description>1:avtive </description>
      </entry>
      <entry value="1" name="STATE_PRE_ON">
        <description>1:avtive</description>
      </entry>
      <entry value="2" name="STATE_CHARGE">
        <description>1:avtive</description>
      </entry>
    </enum> 
    
    <message id="196" name="UAT_BATTERY_STATUS">
      <description>UAT_BATTERY_STATUS</description>
      <field type="uint32_t" name="device_id">Battery ID</field>
      <field type="uint16_t" name="state" enum="UAT_BATTERY_STATE"> bitmask of battery state</field>
      <field type="uint8_t" name="health" units="%"> </field>
      <field type="uint16_t" name="voltage_battery" units="mV" invalid="UINT16_MAX">Battery voltage</field>
      <field type="int16_t" name="current_battery" units="mA" invalid="-1">Battery current</field>
      <field type="int8_t" name="battery_remaining" units="%" invalid="-1">Battery energy remaining</field>
      <field type="uint32_t" name="time_remaining" units="s" invalid="0">Remaining battery time</field>
      <field type="int8_t" name="temperature" units="cdegC" invalid="-1">Battery energy remaining</field>
      <field type="uint16_t" name="cycle_count" invalid="UINT16_MAX">Charge/discharge cycle count. UINT16_MAX: field not provided.</field>
      <field type="uint16_t[14]" name="voltages" units="mV" invalid="[UINT16_MAX]">Battery voltage of cells 1 to 14</field>
    </message>
    
```



# 航点交互逻辑说明

参考mavlink官方流程说明

https://mavlink.io/en/services/mission.html

# 载荷设备协议说明

## 照明设备

### 控制指令

使用通用指令帧#189 UAT_COMMON_CONTROL

#### #10 SET_LIGHT_SWITCH

| 关键条目 | 内容说明           |
| -------- | ------------------ |
| enable   | 照明开关 1:开 0:关 |

#### #11 SET_LIGHT_BRIGHTNESS

| 关键条目   | 内容说明                      |
| ---------- | ----------------------------- |
| brightness | 照明亮度调节 百分比控制 0-100 |



#### #12 SET_LIGHT_FLASH

| 关键条目 | 内容说明                |
| -------- | ----------------------- |
| enable   | 闪烁模式开关  1:开 0:关 |



### 状态反馈

使用通用状态反馈帧 #195 UAT_COMMON_STATUS

#### #1 TYPE_LIGHT

| 关键条目 | 内容说明    |                                                              |
| -------- | ----------- | ------------------------------------------------------------ |
| param1   | state       | 探照灯类型：<br />param1(bitmask状态)<br />bit0:开关状态<br />bit1:闪烁状态<br />bit[2:3]:闪烁类型 |
| param2   | brightness  | 亮度百分比                                                   |
| param4   | temp_light  | 灯温度                                                       |
| param5   | temp_camera | 镜头温度                                                     |





# error_code  提示



## 第一消息组

| acc  内容                                         |                                                  | 处理                           | 偏移<br/>(0x1<<n) | 组   | 状态 | 等级     |
| ------------------------------------------------- | ------------------------------------------------ | ------------------------------ | ----------------- | ---- | ---- | -------- |
| Preflight Fail: Accel %u uncalibrated             | 预飞检查过程中发现某个加速度计（Accel）未经校准  | 重新校准                       | 0                 | 1    | 完成 | critical |
| Preflight Fail: no valid data from Accel %u       | 预飞检查过程中从加速度计Accel(n)获取的数据无效   | 重启或重新校准加速度计         | 1                 | 1    | 完成 | critical |
| Preflight Fail: Accel Range, hold still on arming | 加速度计（Accel）的量程范围存在问题              | 解除锁定之前保持静止或重新校准 | 2                 | 1    | 完成 | critical |
| Preflight Fail: Accel Sensor %u missing           | 加速度传感器丢失或无法正常工作                   | 重启、重新校准加速度计、排查   | 3                 | 1    | 完成 | critical |
|                                                   |                                                  |                                |                   |      |      |          |
| Accel %" PRIu8 " clipping, not safe to fly!       | 加速度计实例存在剪切（clipping）现象，飞行不安全 | 更换加速度计，或升级硬件       | 5                 | 4    |      | critical |
|                                                   |                                                  |                                |                   |      |      |          |
|                                                   |                                                  |                                |                   |      |      |          |
|                                                   |                                                  |                                |                   |      |      |          |



| gyro  内容                                 |                                                    | 处理                         | 偏移<br/>(0x1<<n) | 组   | 状态 | 等级     |
| ------------------------------------------ | -------------------------------------------------- | ---------------------------- | ----------------- | ---- | ---- | -------- |
| Preflight Fail: no valid data from Gyro %u | 某个陀螺仪传感器没有提供有效数据                   | 重启、重新校准加速度计、排查 | 8                 | 1    | 完成 | critical |
| Preflight Fail: Gyro %u uncalibrated       | 某个陀螺仪传感器未经校准                           | 重启、重新校准加速度计、排查 | 9                 | 1    | 完成 | critical |
| Preflight Fail: Gyro Sensor %u missing     | 某个陀螺仪传感器缺失                               | 重启、重新校准加速度计、排查 | 10                | 1    | 完成 | critical |
|                                            |                                                    |                              |                   |      |      |          |
| Preflight Fail: Gyros still moving         | 表示陀螺仪还在运动中，需要等待陀螺仪稳定后进行飞行 | 重启、重新校准加速度计、排查 | 12                |      |      |          |
|                                            |                                                    |                              |                   |      |      |          |





| MAG  内容                                          |                                                              | 处理                                 | 偏移<br/>(0x1<<n) | 组   | 状态 | 等级     |
| -------------------------------------------------- | ------------------------------------------------------------ | ------------------------------------ | ----------------- | ---- | ---- | -------- |
| Preflight Fail: no valid data from Compass %u      | 预飞检测期间，从指定的磁罗盘传感器（Compass）中没有获得有效的数据 | 重启、重新校准                       | 14                | 1    | 完成 | critical |
| Preflight Fail: Compass %u uncalibrated            | 预飞检测期间，指定的磁罗盘传感器（Compass）未进行校准        | 重启、重新校准                       | 15                | 1    | 完成 | critical |
| Preflight Fail: Compass %u fault                   | 预飞检测期间，指定的磁罗盘传感器（Compass）出现故障          | 重启、重新校准                       | 16                | 1    | 完成 | critical |
| Preflight Fail: Compass Sensor %u missing          | 预飞检测期间，缺少指定的磁罗盘传感器                         | 重启、重新校准                       | 17                | 1    | 完成 | critical |
|                                                    |                                                              |                                      |                   |      |      |          |
| Preflight Fail: mag field inconsistency            | 磁场一致性检查失败                                           | 可能是由于磁场干扰或传感器故障导致的 | 19                |      |      |          |
| Preflight Fail: Compasses %d° inconsistent         | 罗盘传感器的数据不一致                                       | 1重启、重新校准                      | 20                |      |      |          |
| Preflight Fail: Compass not calibrated             | 表示罗盘未校准，罗盘校准是飞行前的必要步骤                   |                                      | 21                |      |      |          |
| Stopping compass use! Check calibration on landing | 停止使用罗盘！在着陆时检查校准                               | 在着陆时检查罗盘状态和校准           | 22                |      |      |          |



| BARO  内容                                 |                                                | 处理                         | 偏移<br/>(0x1<<n) | 组   | 状态 | 等级     |
| ------------------------------------------ | ---------------------------------------------- | ---------------------------- | ----------------- | ---- | ---- | -------- |
| Preflight Fail: no valid data from Baro %u | 在预飞检查期间，来自气压计（Baro）的数据无效   | 重启、重新校准加速度计、排查 | 25                | 1    | 完成 | critical |
| Preflight Fail: Baro Sensor %u missing     | 预飞检查期间，无法检测到指定编号的气压计传感器 | 重启、重新校准加速度计、排查 | 26                | 1    | 完成 | critical |
|                                            |                                                |                              |                   |      |      |          |



| IMU  内容                                         |                                | 处理                         | 偏移<br/>(0x1<<n) | 组   | 状态 | 等级     |
| ------------------------------------------------- | ------------------------------ | ---------------------------- | ----------------- | ---- | ---- | -------- |
| Preflight Fail: Accel %u inconsistent - Check Cal | 某个加速度计传感器的数据不一致 | 重启、重新校准加速度计、排查 | 28                | 1    | 完成 | critical |
| Preflight Fail: Gyro %u inconsistent - Check Cal  |                                |                              | 29                | 1    | 完成 | critical |



| RC  内容                                  |                                                              | 处理                                       | 偏移<br/>(0x1<<n) | 组   | 状态 | 等级     |
| ----------------------------------------- | ------------------------------------------------------------ | ------------------------------------------ | ----------------- | ---- | ---- | -------- |
| "RC calibration check failed"             | 表示遥控器校准检查失败。可能是由于遥控器校准不准确或者错误的校准配置导致的校准检查失败。 | 检查遥控器                                 | 30                | 1    | 完成 | critical |
| Manual control lost                       | 失去手动控制                                                 |                                            | 31                | 2    | 完成 | critical |
| Not arming! Switch to a manual mode first | 无法解锁！请先切换到手动模式                                 | 切换到手动模式，解除其他可能影响解锁的限制 | 32                | 3    | 完成 | critical |
| Kill-switch engaged                       | kill switch被触发                                            |                                            | 33                | 4    | 完成 | critical |
|                                           |                                                              |                                            |                   |      |      |          |
|                                           |                                                              |                                            |                   |      |      |          |



| battery  内容                                              |                                           | 处理                   | 偏移<br/>(0x1<<n) | 组   | 状态 | 等级     |
| ---------------------------------------------------------- | ----------------------------------------- | ---------------------- | ----------------- | ---- | ---- | -------- |
| "Low battery level! Return advised")                       | 电池电量过低，建议返回                    | 尽快返回或更换电池     | 38                | 1    | 完成 | critical |
| Critical battery level!landing advised                     | 电池电量临界，建议降落                    | 尽快找到安全的着陆场地 | 39                | 1    | 完成 | critical |
| Critical battery level!executing RTL                       | 电池电量临界，执行返航                    | 执行返航               | 40                | 1    | 完成 | critical |
| Critical battery level! can't execute RTL, landing instead | 电池电量临界，无法执行返航模式（RTL）     | 适当位置降落           | 41                | 1    | 完成 | critical |
| Critical battery level! landing                            | 电池电量临界                              | 适当位置降落           | 42                | 1    | 完成 | critical |
| Battery failure detected                                   | 电池故障                                  | 适当位置尽快降落       | 43                | 1    | 完成 | critical |
| The battery latch is loose, please check                   | 电池安全旋钮不在位                        | 飞前检测               | 44                | 1    | 完成 | critical |
| battery latch is loose, executing RTL                      | 电池安全旋钮松动                          | 执行返航               | 45                | 1    | 完成 | critical |
| battery latch is loose, can't execute RTL, landing instead | 电池安全旋钮松动，无法执行RTL，执行降落   | 适当位置尽快降落       | 46                | 1    | 完成 | critical |
| battery latch is loose, landing                            | 电池安全旋钮松动，执行降落                | 适当位置尽快降落       | 47                | 1    | 完成 | critical |
| left-battery lose!                                         | 左侧电池丢失                              | 检查电池接线和状态     | 48                | 2    | 完成 | critical |
| right-battery lose!                                        | 右侧电池丢失                              | 检查电池接线和状态     | 49                | 2    | 完成 | critical |
| Dangerously low battery! Shutting system down              | 电池电量过低，系统即将关闭                | 立即降落或更换电池     |                   |      |      |          |
| Preflight Fail: Avionics Power low: %6.2f Volt             | 航空电子设备电压低于某电压值              | 换电池                 |                   |      |      |          |
| CAUTION: Avionics Power low: %6.2f Volt                    | 航空电子设备电压在最低电压至 现在电压之间 | 换电池                 |                   |      |      |          |
| CAUTION: Avionics Power high: %6.2f Volt"                  | 若航空电子设备电压在某电压 以上           | 换电池，检查电池电压   |                   |      |      |          |
| Power redundancy not met: %d instead of %PRId32            | 电源模块数量不足                          | 检查电池               |                   |      |      |          |
| system power unavailable                                   | 系统电源不可用                            | 检查电池               |                   |      |      |          |
|                                                            |                                           |                        |                   |      |      |          |

|                                                       |                                                              | 处理                         | 偏移<br/>(0x1<<n) | 组   | 状态 | 等级     |
| ----------------------------------------------------- | ------------------------------------------------------------ | ---------------------------- | ----------------- | ---- | ---- | -------- |
|                                                       | 卫星信号质量差                                               |                              | 52                | 1    | 完成 | critical |
|                                                       | 估计器估计不稳定.传感器故障、环境干扰或其他问题导致          |                              | 53                | 1    | 完成 | critical |
| Preflight Fail: strong magnetic interference detected | 强磁干扰。这可能是由于周围环境中存在大量磁性物质或其他干扰源导致 | 排查                         | 54                | 1    | 完成 | critical |
| Preflight Fail: High Accelerometer Bias               | 加速度计存在高偏差。这可能是由于传感器故障、环境干扰或其他问题导致 | 排查 调整EKF2_ABL_LIM        | 55                | 2    | 完成 | critical |
| Preflight Fail: High Gyro Bias                        | 陀螺仪存在高偏差。这可能是由于传感器故障、环境干扰或其他问题导致 | 重启、重新校准加速度计、排查 | 56                | 2    | 完成 | critical |
|                                                       |                                                              |                              |                   |      |      |          |
|                                                       |                                                              |                              |                   |      |      |          |
|                                                       |                                                              |                              |                   |      |      |          |
|                                                       |                                                              |                              |                   |      |      |          |



## 第二消息组

| ARM  内容                                         |                                                      | 处理                   | 偏移<br/>(0x1<<n) | 组   | 状态 | 等级     |
| ------------------------------------------------- | ---------------------------------------------------- | ---------------------- | ----------------- | ---- | ---- | -------- |
| Arming denied! Flying with USB is not safe        | USB连接进行飞行是不安全的，因此无法进行解锁/起飞操作 | 检测飞机是否插在数据线 | 0                 | 1    | 完成 | critical |
| Arming denied! No valid mission                   | 缺少有效的任务（任务点）                             | 检查航线               | 1                 | 1    | 完成 | critical |
| Arming denied! Missions require a global position | 任务要求全局定位信息，无法进行解锁                   | 检查导航系统           | 2                 | 1    | 完成 | critical |
| Arming denied! Global position required           | 需要全局定位信息，无法进行解锁                       | 检查导航系统           | 3                 | 1    | 完成 | critical |
| Arming denied! Home position invalid              | 无效的起始点（Home点）位置，无法进行解锁             |                        | 4                 | 1    | 完成 | critical |
| Arming denied! Avoidance system not ready         | 避障系统尚未准备就绪，无法进行解锁                   |                        | 5                 | 1    | 完成 | critical |
| Arming denied! One or more ESCs are offline       | 一个或多个电调离线，无法进行解锁                     |                        | 6                 | 1    | 完成 | critical |
| Arming denied, vehicle outside geofence           | 飞行器超出地理围栏范围，无法进行解锁                 |                        | 7                 | 1    | 完成 | critical |
|                                                   |                                                      |                        |                   |      |      |          |
|                                                   |                                                      |                        |                   |      |      |          |





| ECS  内容 |      | 处理 | 偏移<br/>(0x1<<n) | 组   | 状态 | 等级 |
| --------- | ---- | ---- | ----------------- | ---- | ---- | ---- |
|           |      |      |                   |      |      |      |
|           |      |      |                   |      |      |      |
|           |      |      |                   |      |      |      |
|           |      |      |                   |      |      |      |



