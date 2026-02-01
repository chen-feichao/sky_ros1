#include <mavros/mavros_plugin.h>
#include <pluginlib/class_list_macros.h>
#include <iostream>
#include <std_msgs/Char.h>
#include <angles/angles.h>
#include <mavros_msgs/UAT_Gpos.h>
#include <mavros_msgs/UAT_Lpos.h>
#include <nav_msgs/Odometry.h>
namespace mavros
{
    namespace extra_plugins
    {

        class CUatGpos : public plugin::PluginBase
        {
        public:
            CUatGpos() : PluginBase(),
                         nh("~uat_global_position")

                             {};

            void initialize(UAS &uas_)
            {
                PluginBase::initialize(uas_);
                // /mavros/uat_ros_test/_uat_lpos_pub
                _uat_gpos_pub = nh.advertise<mavros_msgs::UAT_Gpos>("uat_gpos", 50);
                // _odom_sub = nh.subscribe("/mavros/odometry/in", 1, &CUatGpos::odom_cb, this);
            };

            Subscriptions get_subscriptions()
            {
                return {
                    make_handler(&CUatGpos::handle_global_position),
                    make_handler(&CUatGpos::handle_local_position),
                    make_handler(&CUatGpos::handle_odom),
                };
            }

        private:
            ros::NodeHandle nh;           //
            ros::Publisher _uat_gpos_pub; // publish
            ros::Subscriber _odom_sub;
            Eigen::Vector3f _pos_std;
            Eigen::Vector3f _vel_std;
            uint64_t _time_boot_us;
            int16_t _vel_ned[3];

            void handle_global_position(const mavlink::mavlink_message_t *msg, mavlink::common::msg::GPS_RAW_INT &gps_raw)
            {
                auto rosmsg = boost::make_shared<mavros_msgs::UAT_Gpos>();
                rosmsg->header = m_uas->synchronized_header("uat", _time_boot_us);
                // rosmsg->header.stamp = ros::Time::now();
                // rosmsg->header.frame_id = "uat";
                rosmsg->latitude = gps_raw.lat;
                rosmsg->longitude = gps_raw.lon;
                rosmsg->altitude = gps_raw.alt * 0.1f;
                rosmsg->satellites_visible = gps_raw.satellites_visible;
                rosmsg->fix_type = gps_raw.fix_type;
                rosmsg->ground_speed = gps_raw.vel;
                float yaw_deg = gps_raw.yaw == UINT16_MAX ? gps_raw.cog : gps_raw.yaw;

                _vel_ned[0] = rosmsg->ground_speed * cosf(angles::from_degrees(yaw_deg / 1E2));
                _vel_ned[1] = rosmsg->ground_speed * sinf(angles::from_degrees(yaw_deg / 1E2));
                for (uint8_t i = 0; i < 3; i++)
                {
                    rosmsg->ned_vel[i] = _vel_ned[i];
                    rosmsg->pos_std[i] = gps_raw.h_acc * 0.1f;
                    rosmsg->vel_std[i] = gps_raw.vel_acc * 1e-1;
                }
                
                rosmsg->pos_std[2] = gps_raw.v_acc * 0.1f;
                _uat_gpos_pub.publish(rosmsg);
            }

            void handle_local_position(const mavlink::mavlink_message_t *msg, mavlink::common::msg::LOCAL_POSITION_NED &lpos)
            {
                _time_boot_us = lpos.time_boot_ms * 1000;
                // auto rosmsg = boost::make_shared<mavros_msgs::UAT_Lpos>();
                // rosmsg->header.stamp = ros::Time::now();
                // rosmsg->header.frame_id = "uat";
                // rosmsg->ned_pos.x = lpos.x;
                // rosmsg->ned_pos.y = lpos.y;
                // rosmsg->ned_pos.z = lpos.z;
                // rosmsg->ned_vel.x = lpos.vx;
                // rosmsg->ned_vel.y = lpos.vy;
                // rosmsg->ned_vel.z = lpos.vz;
                // _vel_ned[0] = lpos.vx * 100;
                // _vel_ned[1] = lpos.vy * 100;
                _vel_ned[2] = lpos.vz * 100;
                // _uat_lpos_pub.publish(rosmsg);
            }

            void handle_odom(const mavlink::mavlink_message_t *msg, mavlink::common::msg::ODOMETRY &odom_msg)
            {
                Eigen::Vector3f pos_std, vel_std;
                _pos_std(0) = sqrt(odom_msg.pose_covariance[0]);
                _pos_std(1) = sqrt(odom_msg.pose_covariance[6]);
                _pos_std(2) = sqrt(odom_msg.pose_covariance[11]);
                _vel_std(0) = sqrt(odom_msg.velocity_covariance[0]);
                _vel_std(1) = sqrt(odom_msg.velocity_covariance[6]);
                _vel_std(2) = sqrt(odom_msg.velocity_covariance[11]);
            }
        };
    } // namespace extra_plugins
} // namespace mavros

PLUGINLIB_EXPORT_CLASS(mavros::extra_plugins::CUatGpos, mavros::plugin::PluginBase)