#include "master/control_node.hpp"
#include <vofa_bridge/vofa_bridge.h>
#include <rclcpp/rclcpp.hpp>
#include <thread>
#include <chrono>

int main(int argc, char* argv[])
{
    // 初始化 ROS2
    rclcpp::init(argc, argv);
    
    // 创建 control_node 实例
    auto control_node = std::make_shared<master::ControlNode>();
    
    // 获取VOFA+桥接实例
    auto& vofa_bridge = vpie::VofaBridge::Get();
    
    RCLCPP_INFO(control_node->get_logger(), "Starting control node with VOFA+ support...");
    
    // 创建多线程执行器，提高性能
    rclcpp::executors::MultiThreadedExecutor executor;
    executor.add_node(control_node);
    
    // 启动执行器（在单独的线程中运行）
    std::thread executor_thread([&executor]() {
        executor.spin();
    });
    
    // 主循环 - 可以在这里添加控制逻辑
    rclcpp::Rate rate(100); // 100Hz 控制频率
    
    while (rclcpp::ok()) {
        // 获取最新的通道数据（线程安全）
        auto channels_data = control_node->getChannelsData();
        auto link_info_data = control_node->getLinkInfoData();
        
        // 示例：打印控制数据（可以根据需要修改）
        RCLCPP_INFO_THROTTLE(control_node->get_logger(), 
            *control_node->get_clock(), 200, // 每2秒打印一次
            "Ch1: %.2f, Ch2: %.2f, Ch6: %d, RSSI: %d",
            channels_data.ch1, channels_data.ch2, channels_data.ch6,
            link_info_data.uplink_rssi_ant1
        );
        
        // 发送数据到VOFA+进行实时可视化
        // 发送通道数据
        vofa_bridge.SendOnce(
            channels_data.ch1, channels_data.ch2, channels_data.ch6,
            link_info_data.uplink_rssi_ant1, link_info_data.uplink_rssi_ant2,
            link_info_data.uplink_status, link_info_data.uplink_snr
        );
        
        // 在这里添加您的控制算法
        // 例如：
        // double throttle = channels_data.ch1;
        // double steering = channels_data.ch2;
        // int32_t mode_switch = channels_data.ch6;
        
        // 控制逻辑示例：
        // if (mode_switch == 1) {
        //     // 自动模式
        //     // 实现自动控制算法
        // } else if (mode_switch == -1) {
        //     // 手动模式
        //     // 直接使用遥控器输入
        // } else {
        //     // 停止模式
        //     // 停止所有运动
        // }
        
        rate.sleep();
    }
    
    // 清理资源
    executor.cancel();
    executor_thread.join();
    rclcpp::shutdown();
    
    return 0;
}