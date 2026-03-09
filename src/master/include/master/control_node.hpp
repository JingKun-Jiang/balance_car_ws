#ifndef CONTROL_NODE_HPP
#define CONTROL_NODE_HPP

#include <rclcpp/rclcpp.hpp>
#include <crsf_receiver_msg/msg/crsf_channels16.hpp>
#include <crsf_receiver_msg/msg/crsf_link_info.hpp>
#include <std_msgs/msg/u_int8.hpp>
#include <std_msgs/msg/int8.hpp>
#include <mutex>
#include <thread>
#include <atomic>
#include <functional>

using namespace std::chrono_literals;

namespace master {

// 通道数据结构体
struct ChannelsData {
    double ch1;  // 映射到 -1 到 1
    double ch2;  // 映射到 -1 到 1
    double ch3;  // 映射到 -1 到 1
    double ch4;  // 映射到 -1 到 1
    int32_t ch5; // 保持不变
    int32_t ch6; // 三段式按键，映射为 -1, 0, 1
    int32_t ch7; // 保持不变
    int32_t ch8; // 保持不变
    int32_t ch9; // 保持不变
    int32_t ch10; // 保持不变
    int32_t ch11; // 保持不变
    int32_t ch12; // 保持不变
    int32_t ch13; // 保持不变
    int32_t ch14; // 保持不变
    int32_t ch15; // 保持不变
    int32_t ch16; // 保持不变
};

// 连接信息结构体
struct LinkInfoData {
    uint8_t uplink_rssi_ant1;
    uint8_t uplink_rssi_ant2;
    uint8_t uplink_status;
    uint8_t uplink_snr;
    uint8_t active_antenna;
    uint8_t rf_mode;
    uint8_t uplink_tx_power;
    uint8_t downlink_rssi;
    uint8_t downlink_status;
    int8_t downlink_snr;
};

class ControlNode : public rclcpp::Node
{
public:
    ControlNode();
    ~ControlNode();

    // 获取通道数据（线程安全）
    ChannelsData getChannelsData();
    
    // 获取连接信息（线程安全）
    LinkInfoData getLinkInfoData();

private:
    // 订阅者
    rclcpp::Subscription<crsf_receiver_msg::msg::CRSFChannels16>::SharedPtr channels_sub_;
    rclcpp::Subscription<crsf_receiver_msg::msg::CRSFLinkInfo>::SharedPtr link_info_sub_;

    // 数据存储
    ChannelsData channels_data_;
    LinkInfoData link_info_data_;

    // 互斥锁保护数据访问
    std::mutex channels_mutex_;
    std::mutex link_info_mutex_;

    // 回调函数
    void channelsCallback(const crsf_receiver_msg::msg::CRSFChannels16::SharedPtr msg);
    void linkInfoCallback(const crsf_receiver_msg::msg::CRSFLinkInfo::SharedPtr msg);

    // 映射函数
    double mapChannelToRange(int32_t value, int32_t min_val = 174, int32_t max_val = 1811);
    int32_t mapThreeWaySwitch(int32_t value);
};

} // namespace master

#endif // CONTROL_NODE_HPP