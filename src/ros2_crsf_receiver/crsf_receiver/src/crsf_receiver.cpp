#include "crsf_receiver.h"

// 帧率监控变量
static int channels_count = 0; // 通道数据发布次数
static int link_count = 0; // 连接状态发布次数
static auto last_frame_time = std::chrono::steady_clock::now();

CrsfReceiverNode::CrsfReceiverNode(): Node("crsf_reader_node")
{
    // 声明参数并设置默认值
    this->declare_parameter("device", "/dev/ttyUSB0");
    this->declare_parameter("baudrate", CRSF_BAUDRATE);
    this->declare_parameter("link_stats", true);
    this->declare_parameter("receiver_rate", 350);
    this->declare_parameter("serial_timeout", 2); // 串口超时时间（毫秒）

    // 创建发布者
    channels_publisher = this->create_publisher<crsf_receiver_msg::msg::CRSFChannels16>(
        "rc/channels", 
        rclcpp::QoS(10).best_effort().durability_volatile()
    );

    link_publisher = this->create_publisher<crsf_receiver_msg::msg::CRSFLinkInfo>(
        "rc/link", 
        rclcpp::QoS(10).best_effort().durability_volatile()
    );

    // 获取参数值
    device = this->get_parameter("device").as_string();
    int baudrate = this->get_parameter("baudrate").as_int();
    int rate = this->get_parameter("receiver_rate").as_int();
    int serial_timeout = this->get_parameter("serial_timeout").as_int();
    int period = 1000 / rate;

    // 验证参数有效性
    if (rate <= 0 || rate > 1000) {
        RCLCPP_WARN(this->get_logger(), "Invalid receiver_rate: %d, using default 100Hz", rate);
        rate = 100;
        period = 10;
    }

    if (serial_timeout <= 0 || serial_timeout > 100) {
        RCLCPP_WARN(this->get_logger(), "Invalid serial_timeout: %d, using default 1ms", serial_timeout);
        serial_timeout = 1;
    }

    RCLCPP_INFO(this->get_logger(), "Receiver rate is %dhz (period %dms)", rate, period);
    RCLCPP_INFO(this->get_logger(), "Target serial device is: %s", device.c_str());
    RCLCPP_INFO(this->get_logger(), "Selected baudrate: %d", baudrate);
    RCLCPP_INFO(this->get_logger(), "Serial timeout: %dms", serial_timeout);

    // 创建定时器
    timer_ = this->create_wall_timer(
        std::chrono::milliseconds(period), 
        std::bind(&CrsfReceiverNode::main_timer_callback, this)
    );
    
    // 配置串口
    serial.SetDevice(device);
    serial.SetBaudRate(baudrate);
    serial.SetTimeout(serial_timeout); // 使用固定的小超时时间
}

void CrsfReceiverNode::main_timer_callback()
{
    // 尝试打开串口
    if(serial.GetState() == CppLinuxSerial::State::CLOSED) {
        try {
            serial.Open();
            RCLCPP_INFO(this->get_logger(), "Serial port opened successfully: %s", device.c_str());
        } catch(const CppLinuxSerial::Exception& e) {
            RCLCPP_WARN(this->get_logger(), "Can not open serial port: %s", device.c_str());
            return;
        }
    }

    // 读取并解析串口数据
    try {
        if(serial.Available())
        {
            // 清空缓冲区并读取数据
            parser.rx_buffer.clear();
            serial.ReadBinary(parser.rx_buffer);
            if (!parser.rx_buffer.empty()) {
                parser.parse_incoming_bytes();
            }
        }
    } catch(const CppLinuxSerial::Exception& e) {
        RCLCPP_WARN(this->get_logger(), "Error reading serial port: %s", e.what());
        // 尝试重新打开串口
        try {
            serial.Close();
            serial.Open();
        } catch(const CppLinuxSerial::Exception& e) {
            RCLCPP_ERROR(this->get_logger(), "Failed to reopen serial port: %s", e.what());
        }
        return;
    }

    // 发布通道数据
    if(parser.is_channels_actual()) {
        CRSFChannels16 message = convert_to_channels_message(parser.get_channels_values());
        channels_publisher->publish(message);
        channels_count++; // 通道数据发布计数
    }

    // 发布链接状态信息
    if(parser.is_link_statistics_actual()) {
        CRSFLinkInfo message = convert_to_link_info(parser.get_link_info());
        link_publisher->publish(message);
        link_count++; // 连接状态发布计数
    }

    // 计算并打印帧率
    auto current_time = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(current_time - last_frame_time).count();
    if (elapsed >= 1) {
        // RCLCPP_INFO(this->get_logger(), "Channels rate: %d Hz, Link rate: %d Hz", channels_count, link_count);
        channels_count = 0;
        link_count = 0;
        last_frame_time = current_time;
    }
}

CrsfReceiverNode::~CrsfReceiverNode() {
    if(serial.GetState() == CppLinuxSerial::State::OPEN) {
        try {
            serial.Close();
            RCLCPP_INFO(this->get_logger(), "Serial port closed successfully");
        } catch(const CppLinuxSerial::Exception& e) {
            RCLCPP_ERROR(this->get_logger(), "Error closing serial port: %s", e.what());
        }
    }
}