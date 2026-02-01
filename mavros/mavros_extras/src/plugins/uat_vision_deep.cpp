#include <iostream>
#include <mavros/mavros_plugin.h>
#include <mavros_msgs/BatteryStatus.h>
#include <mavros_msgs/UAT_Distsensor.h>

namespace mavros
{
  namespace extra_plugins
  {
    class UatVDeep : public plugin::PluginBase
    {
    public:
      UatVDeep()
          : PluginBase(), _nh("~uat_vision_deep")

                              {};

      void initialize(UAS &uas_)
      {
        PluginBase::initialize(uas_);
        // /mavros/uat_ros_test/mav2ros_pub
        _ros2mav_sub = _nh.subscribe("uat_vdeep", 10, &UatVDeep::uat_vdeep_cb, this);
        memset(&_ros2mav_dist.dis_hor[0], 0xffff, sizeof(_ros2mav_dist.dis_hor));
        memset(&_ros2mav_dist.dis_ver[0], 0xffff, sizeof(_ros2mav_dist.dis_ver));
      };
      Subscriptions get_subscriptions() override
      {
        return {/* Rx disabled */};
      }

    private:
      ros::NodeHandle _nh;
      ros::Subscriber _ros2mav_sub;
      mavlink::standard::msg::UAT_DISTANCE_SENSOR _ros2mav_dist{};
      uint64_t _timestamp_send_ms = 0;
      enum MAV_DIR_HOR
      {
        MAV_DIR_FRONT = 0,
        MAV_DIR_RIGHT = 2,
        MAV_DIR_BACK = 4,
        MAV_DIR_LEFT = 6

      };
      enum MAV_DIR_VER
      {
        MAV_DIR_BOTTOM = 0,
        MAV_DIR_TOP = 1
      };
      void uat_vdeep_cb(const mavros_msgs::UAT_Distsensor &msg)
      {
        // ROS_INFO("vdeep :%d, %d", msg.direction, msg.deep_dis);
        switch (msg.direction)
        {
        case mavros_msgs::UAT_Distsensor::DIR_FRONT:
        {
          if (msg.state == 0)
          {
            _ros2mav_dist.bitmask_hor |= (1 << MAV_DIR_FRONT);
          }
          else
          {
            _ros2mav_dist.bitmask_hor &= !(1 << MAV_DIR_FRONT);
          }
          _ros2mav_dist.dis_hor[MAV_DIR_FRONT] = msg.deep_dis;
          break;
        }
        case mavros_msgs::UAT_Distsensor::DIR_BACK:
        {
          if (msg.state == 0)
          {
            _ros2mav_dist.bitmask_hor |= (1 << MAV_DIR_BACK);
          }
          else
          {
            _ros2mav_dist.bitmask_hor &= !(1 << MAV_DIR_BACK);
          }
          _ros2mav_dist.dis_hor[MAV_DIR_BACK] = msg.deep_dis;
          break;
        }
        case mavros_msgs::UAT_Distsensor::DIR_BOTTOM:
        {
          if (msg.state == 0)
          {
            _ros2mav_dist.bitmask_ver |= (1 << MAV_DIR_BOTTOM);
          }
          else
          {
            _ros2mav_dist.bitmask_ver &= !(1 << MAV_DIR_BOTTOM);
          }
          _ros2mav_dist.dis_ver[MAV_DIR_BOTTOM] = msg.deep_dis;
          break;
        }
        case mavros_msgs::UAT_Distsensor::DIR_RIGHT:
        {
          if (msg.state == 0)
          {
            _ros2mav_dist.bitmask_hor |= (1 << MAV_DIR_RIGHT);
          }
          else
          {
            _ros2mav_dist.bitmask_hor &= !(1 << MAV_DIR_RIGHT);
          }
          _ros2mav_dist.dis_hor[MAV_DIR_RIGHT] = msg.deep_dis;
          break;
        }
        case mavros_msgs::UAT_Distsensor::DIR_LEFT:
        {
          if (msg.state == 0)
          {
            _ros2mav_dist.bitmask_hor |= (1 << MAV_DIR_LEFT);
          }
          else
          {
            _ros2mav_dist.bitmask_hor &= !(1 << MAV_DIR_LEFT);
          }
          _ros2mav_dist.dis_hor[MAV_DIR_LEFT] = msg.deep_dis;
          break;
        }
        case mavros_msgs::UAT_Distsensor::DIR_TOP:
        {
          if (msg.state == 0)
          {
            _ros2mav_dist.bitmask_ver |= (1 << MAV_DIR_TOP);
          }
          else
          {
            _ros2mav_dist.bitmask_ver &= !(1 << MAV_DIR_TOP);
          }
          _ros2mav_dist.dis_ver[MAV_DIR_TOP] = msg.deep_dis;
          break;
        }
        }

        uint64_t now = ros::Time::now().toNSec() * 1e-6;
        if ((now - _timestamp_send_ms) >= 50)
        {
          UAS_FCU(m_uas)->send_message_ignore_drop(_ros2mav_dist);
          // ROS_INFO("dist :%d, %d", _ros2mav_dist.dis_hor[0], _ros2mav_dist.dis_hor[2]);
          _timestamp_send_ms = now;
        }
      }
    };
  } // namespace extra_plugins
} // namespace mavros
#include <pluginlib/class_list_macros.h>
PLUGINLIB_EXPORT_CLASS(mavros::extra_plugins::UatVDeep, mavros::plugin::PluginBase)