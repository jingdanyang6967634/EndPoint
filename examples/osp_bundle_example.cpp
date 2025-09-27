#include "EndPoint/EndPoint.h"
#include "../plugins/UDP/UdpEndPoint.h"
#include <iostream>
#include <memory>
#include <thread>
#include <chrono>

using namespace UMPD::EndPoint;

// 示例事件处理器
class OSPExampleEventHandler : public INetworkEventHandler {
public:
    void onNetworkEvent(const NetworkEvent& event) override {
        switch (event.type) {
            case NetworkEventType::DATA_RECEIVED:
                std::cout << "[OSP] 收到数据来自 " << event.sourceInfo 
                         << ", 长度: " << event.payload.size() << " 字节" << std::endl;
                break;
                
            case NetworkEventType::ERROR_OCCURRED:
                std::cout << "[OSP] 错误: " << event.getErrorMessage() << std::endl;
                break;
        }
    }
};

int main() {
    std::cout << "=== OSP Bundle 机制示例 ===" << std::endl;
    
    try {
        // 注意：在实际应用中，您需要一个完整的OSP环境
        // 这里只是演示API的使用方式
        
        std::cout << "警告：这是一个演示示例，实际使用需要完整的Poco OSP环境!" << std::endl;
        std::cout << "在真实应用中，OSP管理器会自动发现并加载Bundle插件。" << std::endl;
        
        std::cout << "\n使用直接实例化进行演示..." << std::endl;
        
        // 直接创建端口进行演示（模拟OSP的功能）
        auto endpoint = std::make_unique<UDP::UdpMulticastEndPoint>();
        if (!endpoint) {
            std::cerr << "创建UDP组播端口失败!" << std::endl;
            return 1;
        }
        
        // 配置端口
        EndPointConfig config;
        config.endPointId = 1;
        config.endPointType = EndPointType::UDP_MULTICAST;
        config.setNetworkEndpoint("127.0.0.1", 7591);
        config.setExtParam("multicast_group", "239.1.1.1");
        config.setExtParam("ttl", "32");
        config.setExtParam("loopback", "true");
        
        // 设置事件处理器
        OSPExampleEventHandler handler;
        endpoint->setEventHandler(&handler);
        
        // 初始化并开启端口
        if (!endpoint->initialize(config) || !endpoint->open()) {
            std::cerr << "初始化或开启端口失败!" << std::endl;
            return 1;
        }
        
        std::cout << "\n端口已开启，演示扩展参数动态配置..." << std::endl;
        
        // 演示扩展参数动态配置
        std::cout << "当前组播地址: " << endpoint->getExtensionParam("multicast_group") << std::endl;
        
        // 动态更改组播地址
        if (endpoint->setExtensionParam("multicast_group", "239.1.1.2")) {
            std::cout << "扩展参数设置成功!" << std::endl;
            
            if (endpoint->applyExtensionChanges()) {
                std::cout << "配置变更已应用!" << std::endl;
                std::cout << "新组播地址: " << endpoint->getExtensionParam("multicast_group") << std::endl;
            } else {
                std::cout << "配置变更应用失败!" << std::endl;
            }
        }
        
        // 发送测试数据
        std::vector<uint8_t> testData = {0x4F, 0x53, 0x50, 0x21}; // "OSP!"
        if (endpoint->send(testData)) {
            std::cout << "测试数据发送成功!" << std::endl;
        }
        
        // 等待一段时间
        std::this_thread::sleep_for(std::chrono::seconds(2));
        
        // 显示统计信息
        std::cout << "\n=== 统计信息 ===" << std::endl;
        std::cout << "发送字节数: " << endpoint->getSentBytes() << std::endl;
        std::cout << "接收字节数: " << endpoint->getReceivedBytes() << std::endl;
        std::cout << "发送包数: " << endpoint->getSentPackets() << std::endl;
        std::cout << "接收包数: " << endpoint->getReceivedPackets() << std::endl;
        
        // 关闭端口
        endpoint->close();
        

        std::cout << "\n=== OSP Bundle 机制的优势 ===" << std::endl;
        std::cout << "1. 动态插件加载：支持运行时加载和卸载通信协议插件" << std::endl;
        std::cout << "2. 服务发现：自动发现和注册端点提供者服务" << std::endl;
        std::cout << "3. 依赖管理：Bundle间的依赖关系管理" << std::endl;
        std::cout << "4. 版本控制：支持插件版本兼容性检查" << std::endl;
        std::cout << "5. 热更新：支持插件的热插拔和更新" << std::endl;
        
        std::cout << "\n要使用完整的OSP功能，请:" << std::endl;
        std::cout << "1. 配置Poco OSP运行环境" << std::endl;
        std::cout << "2. 将插件编译为Bundle (.bndl文件)" << std::endl;
        std::cout << "3. 参考 service_usage_example.cpp 了解正确的OSP服务用法" << std::endl;
        
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "示例执行失败: " << e.what() << std::endl;
        return 1;
    }
}