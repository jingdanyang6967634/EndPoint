#include "EndPoint/EndPoint.h"
#include "../plugins/TCP/TcpEndPoint.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <string>

using namespace UMPD::EndPoint;

// TCP服务端事件处理器
class TcpServerEventHandler : public INetworkEventHandler {
public:
    void onNetworkEvent(const NetworkEvent& event) override {
        switch (event.type) {
            case NetworkEventType::DATA_RECEIVED:
                std::cout << "收到来自客户端 " << event.sourceInfo 
                         << " 的数据，长度: " << event.payload.size() << " 字节" << std::endl;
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
    std::cout << "=== TCP服务端示例 ===" << std::endl;
    
    // 直接创建TCP服务端
    auto endpoint = std::make_unique<TCP::TcpServerEndPoint>();
    if (!endpoint) {
        std::cerr << "创建TCP服务端失败!" << std::endl;
        return 1;
    }
    
    // 配置端口
    EndPointConfig config;
    config.endPointId = 1;
    config.endPointType = EndPointType::TCP_SERVER;
    config.setNetworkEndpoint("127.0.0.1", 9598);
    config.setExtParam("max_connections", "10");
    config.setExtParam("timeout", "30");
    
    // 设置事件处理器
    TcpServerEventHandler handler;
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
    
    std::cout << "TCP服务端已启动，监听地址: " << config.localEndpoint << std::endl;
    std::cout << "等待客户端连接..." << std::endl;
    
    // 运行服务器
    std::cout << "\n服务器运行中，按 Enter 键发送广播消息，输入 'quit' 退出..." << std::endl;
    
    std::string input;
    while (true) {
        std::getline(std::cin, input);
        
        if (input == "quit") {
            break;
        }
        
        if (!input.empty()) {
            // 发送广播消息到所有客户端
            std::vector<uint8_t> data(input.begin(), input.end());
            if (endpoint->send(data)) {
                std::cout << "广播消息已发送: " << input << std::endl;
            } else {
                std::cout << "发送失败（可能没有连接的客户端）" << std::endl;
            }
        } else {
            // 发送心跳消息
            std::string heartbeat = "HEARTBEAT";
            std::vector<uint8_t> data(heartbeat.begin(), heartbeat.end());
            if (endpoint->send(data)) {
                std::cout << "心跳消息已发送" << std::endl;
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
    std::cout << "\n服务器已关闭." << std::endl;
    

    return 0;
}