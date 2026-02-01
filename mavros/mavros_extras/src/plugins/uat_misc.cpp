#include <geometry_msgs/PoseStamped.h>
#include <iostream>
#include <mavros/mavros_plugin.h>
#include <mavros_msgs/UAT_OffboardState.h>
#include <mavros_msgs/UAT_CommonCtl.h>
#include <mavros_msgs/State.h>
#include <mavros_msgs/CommandLong.h>
#include <mavros_msgs/CommandAck.h>
#include <mavros_msgs/SetMode.h>
#include <pluginlib/class_list_macros.h>
#include <std_msgs/Char.h>
#include <tf/tf.h>
#include <ros/ros.h>
namespace mavros
{
  namespace extra_plugins
  {
    using mavlink::common::MAV_CMD;
    using mavlink::common::MAV_RESULT;
    using utils::enum_value;
    class CUatMisc : public plugin::PluginBase
    {
    public:
      CUatMisc()
          : PluginBase(), nh("~uat_misc")

                              {};

      void initialize(UAS &uas_)
      {
        PluginBase::initialize(uas_);
        // /mavros/uat_ros_test/msg_sub2
        hw_state_sub = nh.subscribe("offbard_state", 10, &CUatMisc::offb_state_cb, this);

        _cmd_fill_light_srv = nh.advertiseService("/uat/cmd_fill_light", &CUatMisc::common_cmd_cb, this);

        // hw_state_timer = nh.createWallTimer(ros::WallDuration(1.0),
        //                                     &CUatMisc::offb_state_cb, this);
      };

      Subscriptions get_subscriptions()
      {
        return {
            make_handler(&CUatMisc::handle_vehicle_command_int),
            make_handler(&CUatMisc::handle_vehicle_command_long),
            make_handler(&CUatMisc::handle_uat_common_cmd),
            make_handler(&CUatMisc::handle_sky_hangar_periphery_info),
            // make_handler(&CUatMisc::handle_sys_status),
        };
      }

    private:
      ros::NodeHandle nh;
      ros::Subscriber hw_state_sub;
      ros::WallTimer hw_state_timer;
      uint64_t _timestamp_send_ms = 0;

      ros::ServiceServer _cmd_fill_light_srv;
      ros::ServiceServer _cmd_get_version_srv;

      void offb_state_cb(const mavros_msgs::UAT_OffboardState &msg)
      {

        mavlink::standard::msg::UAT_OFFBOARD_STATE offb_state{};
        offb_state.temperature = msg.tempratue;
        // ROS_INFO("offb_state_cb :%d", offb_state.temperature);
        UAS_FCU(m_uas)->send_message_ignore_drop(offb_state);
      }

      void handle_vehicle_command_int(const mavlink::mavlink_message_t *msg, mavlink::common::msg::COMMAND_INT &cmd)
      {
        ROS_INFO("handle_vehicle_command_int :%.d", cmd.command);
        // auto rosmsg = boost::make_shared<mavros_msgs::UAT_Lpos>();
      }

      void handle_vehicle_command_long(const mavlink::mavlink_message_t *msg, mavlink::common::msg::COMMAND_LONG &cmd)
      {
        ROS_INFO("handle_vehicle_command_long %d", cmd.command);
        if (cmd.command == enum_value(MAV_CMD::START_RX_PAIR))
        {
          auto ctl_client = nh.serviceClient<mavros_msgs::UAT_CommonCtl>("common_cmd");
          mavros_msgs::UAT_CommonCtl ctl_cmd;
          ctl_cmd.request.cmd = ctl_cmd.request.CMD_TYPE_DATALINK_PAIR_CTL;
          ctl_cmd.request.param1 = true;
          if (ctl_client.call(ctl_cmd) && ctl_cmd.response.ok)
          {
            ROS_INFO("ctl_cmd.response :%d, %.d", ctl_cmd.response.res_cmd, ctl_cmd.response.ok);
          }
          
          auto cmd_ack_client = nh.serviceClient<mavros_msgs::CommandAck>("/mavros/cmd/command_ack");
          mavros_msgs::CommandAck cmd_ack;
          cmd_ack.request.command = enum_value(MAV_CMD::START_RX_PAIR);
          cmd_ack.request.progress =  enum_value(MAV_RESULT::ACCEPTED);
          if (cmd_ack_client.call(cmd_ack))
          {
            ROS_INFO(" cmd_ack.response :%d, %.d", ctl_cmd.response.res_cmd, ctl_cmd.response.ok);
          }
        }
      }
      
      
      
      void handle_uat_common_cmd(const mavlink::mavlink_message_t *msg, mavlink::standard::msg::UAT_COMMON_CONTROL &cmd)
      {
        // auto ctl_client = nh.serviceClient<mavros_msgs::UAT_CommonCtl>("/uat/cmd_fill_light");
        mavros_msgs::UAT_CommonCtl ctl_cmd;
        switch (static_cast<mavlink::standard::UAT_COMMON_CMD>(cmd.command))
        {
        case mavlink::standard::UAT_COMMON_CMD::VISION_PRECLAND_CTL:
        {
          auto ctl_client = nh.serviceClient<mavros_msgs::UAT_CommonCtl>("/uat/cmd_vision_precland");
          ctl_cmd.request.cmd = 5;  // CMD_TYPE_VISION_PRECLAND_CTL
          ctl_cmd.request.param1 = cmd.param1;
          ctl_cmd.request.param2 = cmd.param2;
          ROS_INFO("send cmd_vision_precland request: %d, %d, %d", ctl_cmd.request.cmd, cmd.param1, cmd.param2);
          if (ctl_client.call(ctl_cmd) && ctl_cmd.response.ok)
          {
            ROS_INFO("get cmd_vision_precland response :%d, %.d, %d", ctl_cmd.response.param1, ctl_cmd.response.param2, ctl_cmd.response.param3);
          }
          break;
        }
        case mavlink::standard::UAT_COMMON_CMD::ALT_CMD_CTL:
        {
          auto ctl_client = nh.serviceClient<mavros_msgs::UAT_CommonCtl>("/uat/cmd_alt_cmd");
          ctl_cmd.request.cmd = ctl_cmd.request.CMD_TYPE_ALT_CMD_CTL;
          ctl_cmd.request.param1 = cmd.param1;
          ctl_cmd.request.param1 = cmd.param2;
          ROS_INFO("send cmd_alt_cmd request: %d, %d, %d", ctl_cmd.request.cmd, cmd.param1, cmd.param2);
          if (ctl_client.call(ctl_cmd) && ctl_cmd.response.ok)
          {
            ROS_INFO("get cmd_alt_cmd response :%d, %.d, %d", ctl_cmd.response.param1, ctl_cmd.response.param2, ctl_cmd.response.param3);
          }
          break;
        }
        case mavlink::standard::UAT_COMMON_CMD::GET_PERIPHERAL_VERSION:
        {
          auto ctl_client = nh.serviceClient<mavros_msgs::UAT_CommonCtl>("/uat/cmd_get_version");
          ctl_cmd.request.cmd = ctl_cmd.request.CMD_TYPE_GET_PERIPHERAL_VERSION;
          ROS_INFO("send cmd_get_version request: %d, %d, %d", ctl_cmd.request.cmd, cmd.param1, cmd.param2);
          if (ctl_client.call(ctl_cmd) && ctl_cmd.response.ok)
          {
            mavlink::standard::msg::UAT_PERIPHERAL_VERSION  version{};
            version.firmware_version = ctl_cmd.response.param1 << 24 | ctl_cmd.response.param2 << 16 | ctl_cmd.response.param3 << 8;
            UAS_FCU(m_uas)->send_message_ignore_drop(version);
            ROS_INFO("get cmd_get_version response :%d, %.d, %d, %x", ctl_cmd.response.param1, ctl_cmd.response.param2, ctl_cmd.response.param3, version.firmware_version);
          }
          break;
        }
        }
      }

      void handle_sky_hangar_periphery_info(const mavlink::mavlink_message_t *msg, mavlink::standard::msg::SKY_HANGAR_PERIPHERY_INFO &info)
      {
        ROS_INFO("=== SKY_HANGAR_PERIPHERY_INFO ===");
        ROS_INFO("rainfall: %.3f", info.rainfall);
        ROS_INFO("wind_speed: %.3f m/s", info.wind_speed);
        ROS_INFO("wind_direction: %.3f deg", info.wind_direction);
        ROS_INFO("uv_intensity: %.3f", info.uv_intensity);
        ROS_INFO("light_intensity: %.3f", info.light_intensity);
        ROS_INFO("outdoor_temperature: %.3f", info.outdoor_temperature);
        ROS_INFO("indoor_temperature: %.3f", info.indoor_temperature);
        ROS_INFO("indoor_humidity: %.3f", info.indoor_humidity);
        ROS_INFO("outdoor_humidity: %.3f", info.outdoor_humidity);
        ROS_INFO("pressure: %.3f", info.pressure);
        ROS_INFO("================================");

        mavlink::standard::msg::SKY_HANGAR_PERIPHERY_INFO aaaa;
        aaaa.rainfall = 1;
        UAS_FCU(m_uas)->send_message_ignore_drop(aaaa);

      }

      bool common_cmd_cb(mavros_msgs::UAT_CommonCtl::Request &req,
                         mavros_msgs::UAT_CommonCtl::Response &res)
      {

        res.res_cmd = req.cmd;
        bool Trans2Vehicle = false;
        mavlink::standard::msg::UAT_COMMON_CONTROL cmd{};
        cmd.command = req.cmd;
        cmd.param1 = req.param1;
        cmd.param2 = req.param2;
        cmd.param3 = req.param3;
        cmd.param4 = req.param4;
        cmd.param5 = req.param5;
        cmd.param6 = req.param6;
        cmd.param7 = req.param7;
        switch(req.cmd)
        {
        case mavros_msgs::UAT_CommonCtl::Request::CMD_TYPE_FILL_LIGHT_CTL:
        {
          res.ok = true;
          res.param1 = 1024;
          Trans2Vehicle = true;
          break;
        }
        }
        // cmd.command =
        if (Trans2Vehicle)
        {
          UAS_FCU(m_uas)->send_message_ignore_drop(cmd);
          ROS_INFO("send uat_common_cmd to vehicle %d", cmd.command);
        }

        
        return true;
      }
    };
  } // namespace extra_plugins
} // namespace mavros

PLUGINLIB_EXPORT_CLASS(mavros::extra_plugins::CUatMisc, mavros::plugin::PluginBase)