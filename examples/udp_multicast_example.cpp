#include "EndPoint/EndPoint.h"
#include "../plugins/UDP/UdpEndPoint.h"
#include <iostream>
#include <thread>
#include <chrono>

using namespace UMPD::EndPoint;

// 示例事件处理器
class ExampleEventHandler : public INetworkEventHandler {
public:
    void onNetworkEvent(const NetworkEvent& event) override {
        switch (event.type) {
            case NetworkEventType::DATA_RECEIVED:
                std::cout << "收到数据来自 " << event.sourceInfo 
                         << ", 长度: " << event.payload.size() << " 字节" << std::endl;
                std::cout << "数据内容: ";
                for (auto byte : event.payload) {
                    std::cout << std::hex << static_cast<int>(byte) << " ";
                }
                std::cout << std::dec << std::endl;
                break;
                
            case NetworkEventType::ERROR_OCCURRED:
                std::cout << "错误: " << event.getErrorMessage() << std::endl;
                break;
        }
    }
};

int main() {
    std::cout << "=== UDP组播端口示例 ===" << std::endl;
    
    // 直接创建UDP组播端口
    auto endpoint = std::make_unique<UDP::UdpMulticastEndPoint>();
    if (!endpoint) {
        std::cerr << "创建UDP组播端口失败!" << std::endl;
        return 1;
    }
    
    // 配置端口
    EndPointConfig config;
    config.endPointId = 1;
    config.endPointType = EndPointType::UDP_MULTICAST;
    config.setNetworkEndpoint("192.168.1.10", 7591);
    config.setExtParam("multicast_group", "239.1.1.1");
    config.setExtParam("ttl", "32");
    config.setExtParam("loopback", "true");  // 允许回环，便于测试
    
    // 设置事件处理器
    ExampleEventHandler handler;
    endpoint->setEventHandler(&handler);
    
    // 初始化并开启端口
    if (!endpoint->initialize(config)) {
        std::cerr << "初始化端口失败!" << std::endl;
        return 1;
    }
    
    if (!endpoint->open()) {
        std::cerr << "开启端口失败!" << std::endl;
        return 1;
    }
    
    std::cout << "UDP组播端口已开启，监听地址: " << config.localEndpoint << std::endl;
    std::cout << "组播地址: " << config.getMulticastGroup() << std::endl;
    
    // 发送测试数据
    std::vector<uint8_t> testData = {0x48, 0x65, 0x6C, 0x6C, 0x6F}; // "Hello"
    
    std::cout << "\n发送测试数据..." << std::endl;
    if (endpoint->send(testData)) {
        std::cout << "数据发送成功!" << std::endl;
    } else {
        std::cout << "数据发送失败!" << std::endl;
    }
    
    // 等待接收数据
    std::cout << "\n等待接收数据（10秒）..." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(10));
    
    // 显示统计信息
    std::cout << "\n=== 统计信息 ===" << std::endl;
    std::cout << "发送字节数: " << endpoint->getSentBytes() << std::endl;
    std::cout << "接收字节数: " << endpoint->getReceivedBytes() << std::endl;
    std::cout << "发送包数: " << endpoint->getSentPackets() << std::endl;
    std::cout << "接收包数: " << endpoint->getReceivedPackets() << std::endl;
    
    // 关闭端口
    endpoint->close();
    std::cout << "\n端口已关闭." << std::endl;
    

    return 0;
}