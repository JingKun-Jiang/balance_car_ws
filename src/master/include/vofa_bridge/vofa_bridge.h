#pragma once

#include <arpa/inet.h>
#include <fmt/chrono.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <chrono>
#include <cstring>
#include <fstream>
#include <string_view>
#include <vector>
#include "array"
#include "fstream"

namespace vpie {
class VofaBridge {
   private:
    template <std::size_t len>
    struct [[gnu::packed]] Frame {
        std::array<float, len> data{};
        std::array<unsigned char, 4> tail{};
    };

    void Open(std::string_view ip, unsigned short port);

    void Close() const;

   public:
    /**
     * @brief 直接发送一次数据
     *
     * @param data 发送的数据
     */
    template<typename... T>
    void SendOnce(T&&... data) {
        Frame<sizeof...(T)> frame{};
        frame.data = {static_cast<float>(data)...};
        frame.tail = data_tail_;
        sendto(sock_fd_, reinterpret_cast<char*>(&frame), sizeof(frame), 0, reinterpret_cast<sockaddr*>(&addr_serv_),
               sizeof(addr_serv_));
    }

    /**
     * @brief 向缓冲区尾部插入指定数据
     *
     * @param data 插入的数据
     */
    template<typename... T>
    void PushData(T&&... data) { (..., data_buffer_.push_back(static_cast<float>(data))); }
    /**
     * @brief 重新赋值缓冲区所有数据
     *
     * @param data 赋值的数据
     */
    template<typename... T>
    void AssignData(T&&... data) {
        data_buffer_.resize(sizeof...(T));
        data_buffer_ = {static_cast<float>(data)...};
    }

    /**
     * @brief 将缓冲区指定下标位置设置为给定数据
     *
     * @param index 设置的下标
     * @param data 设置的数据
     */
    template<typename T>
    void SetData(std::size_t index, T&& data) {
        if (index > data_buffer_.size() - 1)
            data_buffer_.resize(index + 1);
        data_buffer_[index] = static_cast<float>(data);
    }

    template <typename... T>
    void Record(T&&... value) {
        if (!ofs.is_open())
            ofs.open(fmt::format("vofa_record-{:%Y-%m-%d %H:%M:%S}.txt", fmt::localtime(std::time(nullptr))));
        ofs << std::chrono::steady_clock::now().time_since_epoch().count() << ' ';
        ((ofs << value << ' '), ...) << '\n';
        ofs.flush();
    }

    /**
     * @brief 发送缓冲区内的所有数据
     */
    void SendData();

    /**
     * @brief 清空缓冲区内的所有数据
     */
    void ClearData();

    /**
     * @brief 重置与vofa+的连接
     *
     * @param ip vofa+监听ip
     * @param port vofa+监听端口
     */
    void Reset(std::string_view ip, unsigned short port);

    /**
     * @brief 获取一个VofaBridge实例引用
     */
    static VofaBridge& Get();

    ~VofaBridge();

    VofaBridge(const VofaBridge&) = delete;

   private:
    VofaBridge();

    int sock_fd_{};
    sockaddr_in addr_serv_{};
    std::vector<float> data_buffer_{};
    constexpr static std::array<unsigned char, 4> data_tail_{0x00, 0x00, 0x80, 0x7f};

    std::ofstream ofs{};
};
}  // namespace vpie