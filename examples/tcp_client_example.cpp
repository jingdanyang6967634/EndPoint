#include "EndPoint/EndPoint.h"
#include "../plugins/TCP/TcpEndPoint.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <string>

using namespace UMPD::EndPoint;

// TCP客户端事件处理器
class TcpClientEventHandler : public INetworkEventHandler {
public:
    void onNetworkEvent(const NetworkEvent& event) override {
        switch (event.type) {
            case NetworkEventType::DATA_RECEIVED:
                std::cout << "收到服务器数据，长度: " << event.payload.size() << " 字节" << std::endl;
                std::cout << "数据内容: ";
                for (auto byte : event.payload) {
                    if (byte >= 32 && byte <= 126) {
                        std::cout << static_cast<char>(byte);
                    } else {
                        std::cout << "[" << std::hex << static_cast<int>(byte) << "]";
                    }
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
    std::cout << "=== TCP客户端示例 ===" << std::endl;
    
    // 直接创建TCP客户端
    auto endpoint = std::make_unique<TCP::TcpClientEndPoint>();
    if (!endpoint) {
        std::cerr << "创建TCP客户端失败!" << std::endl;
        return 1;
    }
    
    // 配置端口
    EndPointConfig config;
    config.endPointId = 2;
    config.endPointType = EndPointType::TCP_CLIENT;
    config.setNetworkEndpoint("0.0.0.0", 0);  // 客户端本地地址可以任意
    config.setExtParam("remote_endpoint", "127.0.0.1:9598");  // 服务器地址
    config.setExtParam("timeout", "30");
    
    // 设置事件处理器
    TcpClientEventHandler handler;
    endpoint->setEventHandler(&handler);
    
    // 初始化并开启端口
    if (!endpoint->initialize(config)) {
        std::cerr << "初始化端口失败!" << std::endl;
        return 1;
    }
    
    std::cout << "正在连接到服务器 " << config.getExtParam("remote_endpoint") << "..." << std::endl;
    
    if (!endpoint->open()) {
        std::cerr << "连接服务器失败!" << std::endl;
        return 1;
    }
    
    std::cout << "已连接到服务器!" << std::endl;
    
    // 客户端交互
    std::cout << "\n客户端已连接，输入消息发送到服务器，输入 'quit' 退出..." << std::endl;
    
    std::string input;
    while (true) {
        std::getline(std::cin, input);
        
        if (input == "quit") {
            break;
        }
        
        if (!input.empty()) {
            // 发送消息到服务器
            std::vector<uint8_t> data(input.begin(), input.end());
            if (endpoint->send(data)) {
                std::cout << "消息已发送: " << input << std::endl;
            } else {
                std::cout << "发送失败!" << std::endl;
                break;
            }
        }
    }
    
    // 显示统计信息
    std::cout << "\n=== 统计信息 ===" << std::endl;
    std::cout << "发送字节数: " << endpoint->getSentBytes() << std::endl;
    std::cout << "接收字节数: " << endpoint->getReceivedBytes() << std::endl;
    std::cout << "发送包数: " << endpoint->getSentPackets() << std::endl;
    std::cout << "接收包数: " << endpoint->getReceivedPackets() << std::endl;
    
    // 关闭端口
    endpoint->close();
    std::cout << "\n客户端已断开连接." << std::endl;
    

    return 0;
}