#include "master/control_node.hpp"
#include <algorithm>

namespace master {

ControlNode::ControlNode() : Node("control_node")
{
    // 初始化数据
    channels_data_ = {0.0, 0.0, 0.0, 0.0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    link_info_data_ = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

    // 创建订阅者
    channels_sub_ = this->create_subscription<crsf_receiver_msg::msg::CRSFChannels16>(
        "rc/channels",
        rclcpp::QoS(10).best_effort().durability_volatile(),
        std::bind(&ControlNode::channelsCallback, this, std::placeholders::_1)
    );

    link_info_sub_ = this->create_subscription<crsf_receiver_msg::msg::CRSFLinkInfo>(
        "rc/link",
        rclcpp::QoS(10).best_effort().durability_volatile(),
        std::bind(&ControlNode::linkInfoCallback, this, std::placeholders::_1)
    );

    RCLCPP_INFO(this->get_logger(), "Control node initialized");
}

ControlNode::~ControlNode()
{
    RCLCPP_INFO(this->get_logger(), "Control node shutting down");
}

void ControlNode::channelsCallback(const crsf_receiver_msg::msg::CRSFChannels16::SharedPtr msg)
{
    std::lock_guard<std::mutex> lock(channels_mutex_);
    
    // 映射 ch1-ch4 到 -1 到 1
    channels_data_.ch1 = mapChannelToRange(msg->ch1);
    channels_data_.ch2 = mapChannelToRange(msg->ch2);
    channels_data_.ch3 = mapChannelToRange(msg->ch3);
    channels_data_.ch4 = mapChannelToRange(msg->ch4);
    
    // ch5 保持不变
    channels_data_.ch5 = msg->ch5;
    
    // 映射 ch6 为三段式按键
    channels_data_.ch6 = mapThreeWaySwitch(msg->ch6);
    
    // ch7-ch16 保持不变
    channels_data_.ch7 = msg->ch7;
    channels_data_.ch8 = msg->ch8;
    channels_data_.ch9 = msg->ch9;
    channels_data_.ch10 = msg->ch10;
    channels_data_.ch11 = msg->ch11;
    channels_data_.ch12 = msg->ch12;
    channels_data_.ch13 = msg->ch13;
    channels_data_.ch14 = msg->ch14;
    channels_data_.ch15 = msg->ch15;
    channels_data_.ch16 = msg->ch16;
}

void ControlNode::linkInfoCallback(const crsf_receiver_msg::msg::CRSFLinkInfo::SharedPtr msg)
{
    std::lock_guard<std::mutex> lock(link_info_mutex_);
    
    link_info_data_.uplink_rssi_ant1 = msg->uplink_rssi_ant1.data;
    link_info_data_.uplink_rssi_ant2 = msg->uplink_rssi_ant2.data;
    link_info_data_.uplink_status = msg->uplink_status.data;
    link_info_data_.uplink_snr = msg->uplink_snr.data;
    link_info_data_.active_antenna = msg->active_antenna.data;
    link_info_data_.rf_mode = msg->rf_mode.data;
    link_info_data_.uplink_tx_power = msg->uplink_tx_power.data;
    link_info_data_.downlink_rssi = msg->downlink_rssi.data;
    link_info_data_.downlink_status = msg->downlink_status.data;
    link_info_data_.downlink_snr = msg->downlink_snr.data;
}

ChannelsData ControlNode::getChannelsData()
{
    std::lock_guard<std::mutex> lock(channels_mutex_);
    return channels_data_;
}

LinkInfoData ControlNode::getLinkInfoData()
{
    std::lock_guard<std::mutex> lock(link_info_mutex_);
    return link_info_data_;
}

double ControlNode::mapChannelToRange(int32_t value, int32_t min_val, int32_t max_val)
{
    // 确保值在有效范围内
    value = std::clamp(value, min_val, max_val);
    
    // 映射到 -1 到 1
    double normalized = (static_cast<double>(value) - min_val) / (max_val - min_val);
    return 2.0 * normalized - 1.0;
}

int32_t ControlNode::mapThreeWaySwitch(int32_t value)
{
    // 三段式按键的典型值范围（根据实际遥控器调整）
    const int32_t low_threshold = 500;   // 低位置阈值
    const int32_t high_threshold = 1500; // 高位置阈值
    
    if (value < low_threshold) {
        return -1;  // 低位置
    } else if (value > high_threshold) {
        return 1;   // 高位置
    } else {
        return 0;   // 中位置
    }
}

} // namespace master