#include "EndPoint/IEndPoint.h"
#include "EndPoint/EndPointTypes.h"
#include "../plugins/TCP/TcpEndPoint.h"
#include <iostream>
#include <thread>
#include <chrono>

using namespace UMPD::EndPoint;

/**
 * 简化的TCP服务器示例 - 直接使用端口实现类
 * 在OSP架构中，端口实例通过OSP服务获取
 * 这个示例展示了不依赖OSP框架的基本使用方式
 */
class SimpleTcpEventHandler : public INetworkEventHandler {
public:
    void onNetworkEvent(const NetworkEvent& event) override {
        switch (event.type) {
            case NetworkEventType::DATA_RECEIVED:
                std::cout << "收到TCP数据 [" << event.sourceInfo << "]: ";
                for (uint8_t byte : event.getData()) {
                    std::cout << static_cast<char>(byte);
                }
                std::cout << std::endl;
                break;
                
            case NetworkEventType::ERROR_OCCURRED:
                std::cout << "TCP错误: " << event.getErrorMessage() << std::endl;
                break;
        }
    }
};

int main() {
    std::cout << "=== 简化TCP服务器端口示例 ===" << std::endl;
    
    // 直接创建TCP服务器端口实例
    // 在实际OSP环境中，这会通过OSP服务获取
    auto endpoint = std::make_unique<TCP::TcpServerEndPoint>();
    
    // 配置端口
    EndPointConfig config;
    config.endPointId = 2;
    config.endPointType = EndPointType::TCP_SERVER;
    config.setNetworkEndpoint("127.0.0.1", 8080);
    config.setExtParam("max_connections", "5");
    config.setExtParam("timeout", "30");
    
    // 设置事件处理器
    SimpleTcpEventHandler handler;
    endpoint->setEventHandler(&handler);
    
    // 初始化并开启端口
    if (!endpoint->initialize(config)) {
        std::cerr << "初始化TCP端口失败!" << std::endl;
        return 1;
    }
    
    if (!endpoint->open()) {
        std::cerr << "开启TCP端口失败!" << std::endl;
        return 1;
    }
    
    std::cout << "TCP服务器端口已开启" << std::endl;
    std::cout << "监听地址: " << config.localEndpoint << std::endl;
    std::cout << "最大连接数: " << config.getMaxConnections() << std::endl;
    std::cout << "端口类型: " << typeToString(config.endPointType) << std::endl;
    
    std::cout << "\n等待TCP连接（10秒）..." << std::endl;
    std::cout << "可以使用 telnet 127.0.0.1 8080 进行测试" << std::endl;
    
    // 等待连接和数据
    std::this_thread::sleep_for(std::chrono::seconds(10));
    
    // 显示统计信息
    std::cout << "\n=== 统计信息 ===" << std::endl;
    std::cout << "发送字节数: " << endpoint->getSentBytes() << std::endl;
    std::cout << "接收字节数: " << endpoint->getReceivedBytes() << std::endl;
    std::cout << "发送包数: " << endpoint->getSentPackets() << std::endl;
    std::cout << "接收包数: " << endpoint->getReceivedPackets() << std::endl;
    
    // 关闭端口
    endpoint->close();
    std::cout << "\nTCP端口已关闭." << std::endl;
    
    return 0;
}