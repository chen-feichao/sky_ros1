#include <geometry_msgs/PoseStamped.h>
#include <iostream>
#include <mavros/mavros_plugin.h>
#include <mavros_msgs/BatteryStatus.h>
#include <mavros_msgs/UAT_rosmsg.h>
#include <mavros_msgs/UAT_rossrv.h>
#include <pluginlib/class_list_macros.h>
#include <nav_msgs/Odometry.h>
#include <std_msgs/Char.h>
#include <tf/tf.h>
#include <tf2_eigen/tf2_eigen.h>
namespace mavros
{
    namespace extra_plugins
    {

        class UatAprilTag : public plugin::PluginBase
        {
        public:
            UatAprilTag()
                : PluginBase(), nh("~uat_apriltag")

                                    {};

            void initialize(UAS &uas_) // 此处需注意搞清楚UAS类定义及用法
            {
                PluginBase::initialize(uas_);
                sim_tag_pose_sub = nh.subscribe("/tag/pose", 10, &UatAprilTag::sim_tag_pose_cb, this);
                uat_tag_pose_sub = nh.subscribe("/vision/precision_landing", 10, &UatAprilTag::uat_tag_pose_cb, this);
                tag_conver_pub = nh.advertise<nav_msgs::Odometry>("tag_conver", 10);
            };

            Subscriptions get_subscriptions()
            {
                return {

                };
            }

        private:
            ros::NodeHandle nh;
            ros::Subscriber sim_tag_pose_sub;
            ros::Subscriber uat_tag_pose_sub;
            ros::Publisher tag_conver_pub;
            mavlink::standard::msg::UAT_APRILTAG_HIL _apriltag_data{};
            uint64_t _timestamp_send_ms = 0;
            void sim_tag_pose_cb(const geometry_msgs::PoseStamped &msg)
            {
                Eigen::Affine3d tf_tag2frd;
                try
                {
                    tf_tag2frd = tf2::transformToEigen(m_uas->tf2_buffer.lookupTransform("base_link_frd", "base_link", ros::Time(0)));
                }
                catch (tf2::TransformException &ex)
                {
                    ROS_ERROR_THROTTLE_NAMED(1, "april", "april: Ex: %s", ex.what());
                    return;
                }
           
                // ROS_INFO("pos_raw: %.2f, %.2f, %.2f", msg.pose.position.x, msg.pose.position.y, msg.pose.position.z);

                // // ROS_INFO("ang raw: %.2f, %.2f, %.2f, %.2f", msg.pose.orientation.w, msg.pose.orientation.x, msg.pose.orientation.y, msg.pose.orientation.z);
               

                    
                // Eigen::Vector3d position;
                // // position = Eigen::Vector3d(tf_tag2frd.linear() * Eigen::Vector3d(pos_raw.pose.position.x, pos_raw.pose.position.y, pos_raw.pose.position.z));
                // position = tf_tag2frd * Eigen::Vector3d(msg.pose.position.x, msg.pose.position.y, msg.pose.position.z);
                // ROS_INFO("conver1: %.2f, %.2f, %.2f", position.x(), position.y(), position.z());




                // Eigen::Affine3d position{};
                // tf::poseMsgToEigen(msg.pose, position);
                // Eigen::Affine3d frd_position;
                // frd_position = tf_tag2frd.inverse() * position;

                // Eigen::Vector3d pos;
                // pos = frd_position.translation();
                // // ROS_INFO("pos_con: %.2f, %.2f, %.2f", pos.x(), pos.y(), pos.z());

                
                // Eigen::Quaterniond orientation_temp {};
                // orientation_temp = Eigen::Quaterniond(frd_position.linear());
                // geometry_msgs::Quaternion orientation;
                // tf::quaternionEigenToMsg(orientation_temp, orientation);
                // // ROS_INFO("ang con: %.2f, %.2f, %.2f, %.2f", orientation.w, orientation.x, orientation.y, orientation.z);
                double roll, pitch, yaw;
                Eigen::Quaterniond temp;
                tf::quaternionMsgToEigen(msg.pose.orientation, temp);
                ftf::quaternion_to_rpy(temp, roll, pitch, yaw);
                // ROS_INFO("ang con: %.2f, %.2f, %.2f", roll, pitch, yaw);
                // double yaw1 = ftf::quaternion_get_yaw(temp);
                // ROS_INFO("ang raw: %.2f", yaw1);

                tf::Quaternion quat;
                tf::quaternionMsgToTF(msg.pose.orientation, quat);
                                      // 定义存储r\p\y的容器
                tf::Matrix3x3(quat).getRPY(roll, pitch, yaw); // 进行转换
                // ROS_INFO("ang con: %.2f, %.2f, %.2f", roll, pitch, yaw);
                mavlink::standard::msg::UAT_APRILTAG_HIL mav_tag_msg{};
                mav_tag_msg.position_x = msg.pose.position.x;
                mav_tag_msg.position_y = -msg.pose.position.y;
                mav_tag_msg.position_z = -msg.pose.position.z;
                mav_tag_msg.pitch = pitch;
                mav_tag_msg.roll = roll;
                mav_tag_msg.yaw = -yaw;
                UAS_FCU(m_uas)->send_message_ignore_drop(mav_tag_msg); //
                // ROS_INFO("conver2: %.2f, %.2f, %.2f", mav_tag_msg.position_x, mav_tag_msg.position_y, mav_tag_msg.position_z);

            }
            void uat_tag_pose_cb(const nav_msgs::Odometry &msg)
            {
                //raw data
                // ROS_INFO("tag pose: %.2f, %.2f, %.2f", msg.pose.pose.position.x, msg.pose.pose.position.y, msg.pose.pose.position.z);

                Eigen::Vector3d position{};
                tf::pointMsgToEigen(msg.pose.pose.position, position);

                Eigen::Affine3d tf_frd2camera;
                try
                {
                    tf_frd2camera = tf2::transformToEigen(m_uas->tf2_buffer.lookupTransform("base_link", "camera_link", ros::Time(0)));
                }
                catch (tf2::TransformException &ex)
                {
                    ROS_ERROR_THROTTLE_NAMED(1, "april", "april: Ex: %s", ex.what());
                    return;
                }
                Eigen::Vector3d camera_position;
                camera_position = tf_frd2camera * position;
                _apriltag_data.position_x = -camera_position.x();
                _apriltag_data.position_y = -camera_position.y();
                _apriltag_data.position_z = camera_position.z();

                double roll, pitch, yaw;
                Eigen::Quaterniond temp;
                tf::Quaternion quat;
                tf::quaternionMsgToTF(msg.pose.pose.orientation, quat);
                tf::Matrix3x3(quat).getRPY(roll, pitch, yaw);
                _apriltag_data.yaw = yaw;

                bool data_vaild = msg.pose.covariance[0] > 0.99;
                uint64_t now = ros::Time::now().toNSec() * 1e-6;
                if (((now - _timestamp_send_ms) >= 20) && (data_vaild))
                {
                    UAS_FCU(m_uas)->send_message_ignore_drop(_apriltag_data);
                    _timestamp_send_ms = now;
                    // ROS_INFO("cam_pos1 %.2f, %.2f, %.2f, %.2f", _apriltag_data.position_x, _apriltag_data.position_y, _apriltag_data.position_z, _apriltag_data.yaw);
                }
                // camera_position  = tf_frd2camera.inverse() * position;
                // ROS_INFO("cam_pos2 %.2f, %.2f, %.2f", camera_position.x(), camera_position.y(), camera_position.z());
            }
        };
    } // namespace extra_plugins
} // namespace mavros
PLUGINLIB_EXPORT_CLASS(mavros::extra_plugins::UatAprilTag, mavros::plugin::PluginBase)