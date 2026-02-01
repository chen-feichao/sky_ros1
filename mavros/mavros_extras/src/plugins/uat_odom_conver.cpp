#include <iostream>
#include <mavros/mavros_plugin.h>
#include <tf2_eigen/tf2_eigen.h>
#include <nav_msgs/Odometry.h>
#include <geometry_msgs/TransformStamped.h>

namespace mavros
{
  namespace extra_plugins
  {
    class CUatOdometry : public plugin::PluginBase
    {
    public:
      CUatOdometry()
          : PluginBase(), _nh("~uat_vision_deep")

                              {};

      void initialize(UAS &uas_)
      {
        PluginBase::initialize(uas_);
        // /mavros/uat_ros_test/mav2ros_pub

        odom_sub = _nh.subscribe("/msf_ned_odom", 1, &CUatOdometry::odom_cb, this);
        odom_pub = _nh.advertise<nav_msgs::Odometry>("/mavros/odometry/out", 10);
        frame_id = "odom_ned";
        child_frame_id = "base_link_frd";
      };
      Subscriptions get_subscriptions() override
      {
        return {/* Rx disabled */};
      }

    private:
      ros::NodeHandle _nh;
      ros::Subscriber odom_sub;
      ros::Publisher odom_pub;
      std::string child_frame_id;
      std::string frame_id;
      uint64_t _timestamp_send_ms = 0;

      void odom_cb(const nav_msgs::Odometry::ConstPtr &odom)
      {
        auto trans_odom = boost::make_shared<nav_msgs::Odometry>();
        memcpy(&trans_odom, &odom, sizeof(trans_odom));
        // trans_odom->pose.pose.position.x = - odom->pose.pose.position.x;
        // trans_odom->pose.pose.position.y = - odom->pose.pose.position.y;
        trans_odom->header.frame_id = frame_id;
        trans_odom->child_frame_id = child_frame_id;
        odom_pub.publish(trans_odom);
        // uint64_t now = ros::Time::now().toNSec() * 1e-6;
        // if ((now - _timestamp_send_ms) >= 50)
        // {
        //     ROS_INFO("TEST");
        //   _timestamp_send_ms = now;
        // }
      }
    };
  } // namespace extra_plugins
} // namespace mavros
#include <pluginlib/class_list_macros.h>
PLUGINLIB_EXPORT_CLASS(mavros::extra_plugins::CUatOdometry, mavros::plugin::PluginBase)