#include <mavros/mavros_plugin.h>
#include <pluginlib/class_list_macros.h>
#include <iostream>
#include <std_msgs/Char.h>
#include <mavros_msgs/UAT_Lpos.h>
namespace mavros
{
    namespace extra_plugins
    {

        class CUatLpos : public plugin::PluginBase
        {
        public:
            CUatLpos() : PluginBase(),
                         nh("~uat_local_position")

                             {};

            void initialize(UAS &uas_)
            {
                PluginBase::initialize(uas_);
                // /mavros/uat_ros_test/_uat_lpos_pub
                _uat_lpos_pub = nh.advertise<mavros_msgs::UAT_Lpos>("uat_lpos", 50);
            };

            Subscriptions get_subscriptions()
            {
                return {
                    make_handler(&CUatLpos::handle_local_position),
                };
            }

        private:
            ros::NodeHandle nh;           //
            ros::Publisher _uat_lpos_pub; // publish

            void handle_local_position(const mavlink::mavlink_message_t *msg, mavlink::common::msg::LOCAL_POSITION_NED &lpos)
            {
                auto rosmsg = boost::make_shared<mavros_msgs::UAT_Lpos>();
                
                rosmsg->header = m_uas->synchronized_header("uat", lpos.time_boot_ms);
                rosmsg->ned_pos.x = lpos.x;
                rosmsg->ned_pos.y = lpos.y;
                rosmsg->ned_pos.z = lpos.z;
                rosmsg->ned_vel.x = lpos.vx;
                rosmsg->ned_vel.y = lpos.vy;
                rosmsg->ned_vel.z = lpos.vz;
                _uat_lpos_pub.publish(rosmsg);
                // ROS_INFO("ned :%.2f, %.2f, %.2f, %.2f, %.2f, %.2f", rosmsg->ned_pos.x, rosmsg->ned_pos.y, rosmsg->ned_pos.z, rosmsg->ned_vel.x, rosmsg->ned_vel.y,rosmsg->ned_vel.z);
            }
        };
    } // namespace extra_plugins
} // namespace mavros

PLUGINLIB_EXPORT_CLASS(mavros::extra_plugins::CUatLpos, mavros::plugin::PluginBase)