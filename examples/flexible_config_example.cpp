#include "EndPoint/EndPoint.h"
#include "../plugins/UDP/UdpEndPoint.h"
#include <iostream>
#include <thread>
#include <chrono>

using namespace UMPD::EndPoint;

// 示例事件处理器
class FlexibleConfigEventHandler : public INetworkEventHandler {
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
    std::cout << "=== 灵活的扩展参数配置示例 ===" << std::endl;
    
    // 直接创建UDP组播端口实例
    auto endpoint = std::make_unique<UDP::UdpMulticastEndPoint>();
    if (!endpoint) {
        std::cerr << "创建UDP组播端口失败!" << std::endl;
        return 1;
    }
    
    // 基本配置
    EndPointConfig config;
    config.endPointId = 1;
    config.endPointType = EndPointType::UDP_MULTICAST;
    config.setNetworkEndpoint("127.0.0.1", 7591);
    config.setExtParam("multicast_group", "239.1.1.1");
    config.setExtParam("ttl", "32");
    config.setExtParam("loopback", "true");
    
    // 设置事件处理器
    FlexibleConfigEventHandler handler;
    endpoint->setEventHandler(&handler);
    
    // 初始化并开启端口
    if (!endpoint->initialize(config) || !endpoint->open()) {
        std::cerr << "初始化或开启端口失败!" << std::endl;
        return 1;
    }
    
    std::cout << "UDP组播端口已开启，初始组播地址: " << endpoint->getExtensionParam("multicast_group") << std::endl;
    
    // 方式1：分离设置和应用（适合批量操作）
    std::cout << "\n=== 方式1：分离设置和应用（批量操作） ===" << std::endl;
    
    std::cout << "设置多个参数..." << std::endl;
    endpoint->setExtensionParam("multicast_group", "239.1.1.2");  // 不立即应用
    endpoint->setExtensionParam("ttl", "64");                     // 不立即应用
    endpoint->setExtensionParam("loopback", "false");             // 不立即应用
    
    std::cout << "当前参数还未生效，组播地址仍为: " << endpoint->getExtensionParam("multicast_group") << std::endl;
    
    std::cout << \"一次性应用所有变更...\" << std::endl;
    if (endpoint->applyExtensionChanges()) {
        std::cout << \"所有参数变更已应用!\" << std::endl;
        std::cout << \"新组播地址: \" << endpoint->getExtensionParam(\"multicast_group\") << std::endl;
    }
    
    // 等待一段时间
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    // 方式2：立即应用（适合单个参数快速调整）
    std::cout << \"\n=== 方式2：立即应用（单个参数快速调整） ===\" << std::endl;
    
    std::cout << \"立即更改组播地址...\" << std::endl;
    if (endpoint->setExtensionParam(\"multicast_group\", \"239.1.1.3\", true)) {  // 立即应用
        std::cout << \"组播地址立即更改成功: \" << endpoint->getExtensionParam(\"multicast_group\") << std::endl;
    }
    
    std::cout << \"立即更改TTL...\" << std::endl;
    if (endpoint->setExtensionParam(\"ttl\", \"16\", true)) {  // 立即应用
        std::cout << \"TTL立即更改成功: \" << endpoint->getExtensionParam(\"ttl\") << std::endl;
    }
    
    // 方式3：批量立即应用
    std::cout << \"\n=== 方式3：批量立即应用 ===\" << std::endl;
    
    std::map<std::string, std::string> newParams = {
        {\"multicast_group\", \"239.1.1.4\"},
        {\"ttl\", \"8\"},
        {\"loopback\", \"true\"}
    };
    
    std::cout << \"批量设置并立即应用参数...\" << std::endl;
    if (endpoint->setExtensionParams(newParams, true)) {  // 批量立即应用
        std::cout << \"批量参数立即更改成功!\" << std::endl;
        std::cout << \"最终组播地址: \" << endpoint->getExtensionParam(\"multicast_group\") << std::endl;
        std::cout << \"最终TTL: \" << endpoint->getExtensionParam(\"ttl\") << std::endl;
    }
    
    // 发送测试数据
    std::cout << \"\n发送测试数据...\" << std::endl;
    std::vector<uint8_t> testData = {0x46, 0x6C, 0x65, 0x78}; // \"Flex\"
    endpoint->send(testData);
    
    // 等待接收数据
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    // 显示最终配置
    std::cout << \"\n=== 最终配置 ===\" << std::endl;
    auto finalParams = endpoint->getExtensionParams();
    for (const auto& pair : finalParams) {
        std::cout << pair.first << \" = \" << pair.second << std::endl;
    }
    
    // 显示统计信息
    std::cout << \"\n=== 统计信息 ===\" << std::endl;
    std::cout << \"发送字节数: \" << endpoint->getSentBytes() << std::endl;
    std::cout << \"接收字节数: \" << endpoint->getReceivedBytes() << std::endl;
    std::cout << \"发送包数: \" << endpoint->getSentPackets() << std::endl;
    std::cout << \"接收包数: \" << endpoint->getReceivedPackets() << std::endl;
    
    // 关闭端口
    endpoint->close();
    std::cout << \"\n端口已关闭.\" << std::endl;
    

    std::cout << \"\n=== 设计总结 ===\" << std::endl;
    std::cout << \"1. 分离设置(setExtensionParam)和应用(applyExtensionChanges):\" << std::endl;
    std::cout << \"   - 优势: 支持批量事务性操作，减少网络开销\" << std::endl;
    std::cout << \"   - 适用: 需要同时调整多个相关参数时\" << std::endl;
    
    std::cout << \"\n2. 立即应用(applyImmediately=true):\" << std::endl;
    std::cout << \"   - 优势: 简化API调用，参数立即生效\" << std::endl;
    std::cout << \"   - 适用: 单个参数的快速调整\" << std::endl;
    
    std::cout << \"\n3. 两种方式可以混合使用，提供最大的灵活性!\" << std::endl;
    
    return 0;
}"