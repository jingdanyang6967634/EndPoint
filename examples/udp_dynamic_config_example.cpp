#include "EndPoint/EndPoint.h"
#include "../plugins/UDP/UdpEndPoint.h"
#include <iostream>
#include <thread>
#include <chrono>

using namespace UMPD::EndPoint;

// 示例事件处理器
class DynamicConfigEventHandler : public INetworkEventHandler {
public:
    void onNetworkEvent(const NetworkEvent& event) override {
        switch (event.type) {
            case NetworkEventType::DATA_RECEIVED:
                std::cout << "收到数据来自 " << event.sourceInfo 
                         << ", 长度: " << event.payload.size() << " 字节" << std::endl;
                break;
                
            case NetworkEventType::ERROR_OCCURRED:
                std::cout << "错误: " << event.getErrorMessage() << std::endl;
                break;
        }
    }
};

int main() {
    std::cout << "=== UDP端口动态配置示例 ===" << std::endl;
    
    // 直接创建UDP组播端口
    auto endpoint = std::make_unique<UDP::UdpMulticastEndPoint>();
    if (!endpoint) {
        std::cerr << "创建UDP组播端口失败!" << std::endl;
        return 1;
    }
    
    // 基本配置
    EndPointConfig config;
    config.endPointId = 1;
    config.endPointType = EndPointType::UDP_MULTICAST;
    config.setNetworkEndpoint("192.168.1.10", 7591);
    config.setExtParam("multicast_group", "239.1.1.1");
    config.setExtParam("ttl", "32");
    config.setExtParam("loopback", "true");
    
    // 设置事件处理器
    DynamicConfigEventHandler handler;
    endpoint->setEventHandler(&handler);
    
    // 初始化并开启端口
    if (!endpoint->initialize(config) || !endpoint->open()) {
        std::cerr << "初始化或开启端口失败!" << std::endl;
        return 1;
    }
    
    std::cout << "UDP组播端口已开启，初始组播地址: " << endpoint->getExtensionParam("multicast_group") << std::endl;
    
    // 发送测试数据
    std::vector<uint8_t> testData = {0x48, 0x65, 0x6C, 0x6C, 0x6F}; // "Hello"
    endpoint->send(testData);
    
    // 等待一段时间
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    // 动态更改组播地址
    std::cout << "\n=== 动态更改组播地址（分离方式） ===" << std::endl;
    std::string oldGroup = endpoint->getExtensionParam("multicast_group");
    std::string newGroup = "239.1.1.2";
    
    std::cout << "当前组播地址: " << oldGroup << std::endl;
    std::cout << "更改为新组播地址: " << newGroup << std::endl;
    
    if (endpoint->setExtensionParam("multicast_group", newGroup)) {
        std::cout << "扩展参数设置成功!" << std::endl;
        
        // 应用配置变更
        if (endpoint->applyExtensionChanges()) {
            std::cout << "配置变更已应用!" << std::endl;
        } else {
            std::cout << "配置变更应用失败!" << std::endl;
        }
    } else {
        std::cout << "扩展参数设置失败!" << std::endl;
    }
    
    // 验证变更
    std::string currentGroup = endpoint->getExtensionParam("multicast_group");
    std::cout << "当前组播地址: " << currentGroup << std::endl;
    
    // 动态更改TTL值（立即应用方式）
    std::cout << "\n=== 动态更改TTL值（立即应用方式） ===" << std::endl;
    std::string oldTTL = endpoint->getExtensionParam("ttl");
    std::string newTTL = "64";
    
    std::cout << "当前TTL: " << oldTTL << std::endl;
    std::cout << "更改TTL为: " << newTTL << std::endl;
    
    if (endpoint->setExtensionParam("ttl", newTTL, true)) {  // 立即应用
        std::cout << "TTL立即更改成功，当前值: " << endpoint->getExtensionParam("ttl") << std::endl;
    } else {
        std::cout << "TTL更改失败!" << std::endl;
    }
    
    // 批量设置参数
    std::cout << "\n=== 批量设置扩展参数 ===" << std::endl;
    std::map<std::string, std::string> newParams = {
        {"multicast_group", "239.1.1.3"},
        {"ttl", "16"},
        {"loopback", "false"}
    };
    
    std::cout << "批量设置参数..." << std::endl;
    if (endpoint->setExtensionParams(newParams, true)) {  // 批量立即应用
        std::cout << "批量参数立即更改成功!" << std::endl;
        
        // 显示所有当前参数
        std::cout << "当前所有扩展参数:" << std::endl;
        auto allParams = endpoint->getExtensionParams();
        for (const auto& pair : allParams) {
            std::cout << "  " << pair.first << " = " << pair.second << std::endl;
        }
    } else {
        std::cout << "批量设置参数失败!" << std::endl;
    }
    
    // 继续发送数据验证新配置
    std::cout << "\n发送数据验证新配置..." << std::endl;
    std::vector<uint8_t> newTestData = {0x54, 0x65, 0x73, 0x74}; // "Test"
    endpoint->send(newTestData);
    
    // 等待接收数据
    std::this_thread::sleep_for(std::chrono::seconds(3));
    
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