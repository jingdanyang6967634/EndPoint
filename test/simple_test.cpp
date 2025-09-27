#include "EndPoint/EndPoint.h"
#include "../plugins/UDP/UdpEndPoint.h"
#include "../plugins/TCP/TcpEndPoint.h"
#include <iostream>
#include <cassert>
#include <thread>
#include <chrono>

using namespace UMPD::EndPoint;

// 测试事件处理器
class TestEventHandler : public INetworkEventHandler {
public:
    int dataEventCount = 0;
    int errorEventCount = 0;
    std::vector<uint8_t> lastData;
    
    void onNetworkEvent(const NetworkEvent& event) override {
        switch (event.type) {
            case NetworkEventType::DATA_RECEIVED:
                dataEventCount++;
                lastData = event.payload;
                std::cout << "测试：收到数据事件，长度: " << event.payload.size() << std::endl;
                break;
                
            case NetworkEventType::ERROR_OCCURRED:
                errorEventCount++;
                std::cout << "测试：收到错误事件: " << event.getErrorMessage() << std::endl;
                break;
        }
    }
};

void testDirectInstantiation() {
    std::cout << "\n=== 测试直接实例化模式 ===" << std::endl;
    
    // 测试直接创建不同类型的端口
    auto tcpServer = std::make_unique<TCP::TcpServerEndPoint>();
    auto tcpClient = std::make_unique<TCP::TcpClientEndPoint>();
    auto udpUnicast = std::make_unique<UDP::UdpUnicastEndPoint>();
    auto udpMulticast = std::make_unique<UDP::UdpMulticastEndPoint>();
    
    assert(tcpServer != nullptr);
    assert(tcpClient != nullptr);
    assert(udpUnicast != nullptr);
    assert(udpMulticast != nullptr);
    
    std::cout << "直接实例化测试通过!" << std::endl;
}

void testEndPointConfig() {
    std::cout << "\n=== 测试端口配置 ===" << std::endl;
    
    EndPointConfig config;
    config.endPointId = 100;
    config.endPointType = EndPointType::UDP_MULTICAST;
    
    // 测试网络端点设置和解析
    config.setNetworkEndpoint("192.168.1.10", 7591);
    assert(config.localEndpoint == "192.168.1.10:7591");
    
    std::string address;
    int port;
    assert(config.parseNetworkEndpoint(address, port));
    assert(address == "192.168.1.10");
    assert(port == 7591);
    
    // 测试扩展参数
    config.setExtParam("multicast_group", "239.1.1.1");
    config.setExtParam("ttl", "64");
    assert(config.getMulticastGroup() == "239.1.1.1");
    assert(config.getTTL() == 64);
    
    std::cout << "端口配置测试通过!" << std::endl;
}

void testUdpEndPoint() {
    std::cout << "\n=== 测试UDP端口 ===" << std::endl;
    
    // 直接创建UDP单播端口
    auto endpoint = std::make_unique<UDP::UdpUnicastEndPoint>();
    assert(endpoint != nullptr);
    
    // 配置端口
    EndPointConfig config;
    config.endPointId = 1;
    config.endPointType = EndPointType::UDP_UNICAST;
    config.setNetworkEndpoint("127.0.0.1", 8888);
    
    TestEventHandler handler;
    endpoint->setEventHandler(&handler);
    
    // 测试初始化
    assert(endpoint->initialize(config));
    assert(endpoint->getState() == EndPointState::CLOSED);
    assert(endpoint->getEndPointId() == 1);
    assert(endpoint->getEndPointType() == EndPointType::UDP_UNICAST);
    
    // 测试开启
    assert(endpoint->open());
    assert(endpoint->getState() == EndPointState::OPENED);
    
    // 等待一下确保端口完全开启
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // 测试发送（自环）
    std::vector<uint8_t> testData = {0x01, 0x02, 0x03};
    assert(endpoint->send(testData, "127.0.0.1:8888"));
    
    // 等待接收
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // 检查统计信息
    assert(endpoint->getSentPackets() == 1);
    assert(endpoint->getSentBytes() == 3);
    
    // 测试关闭
    assert(endpoint->close());
    assert(endpoint->getState() == EndPointState::CLOSED);
    
    std::cout << "UDP端口测试通过!" << std::endl;
}

int main() {
    std::cout << "=== UMPD EndPoint 库功能测试 ===" << std::endl;
    std::cout << "库版本: " << VERSION << std::endl;
    
    try {
        testDirectInstantiation();
        testEndPointConfig();
        testUdpEndPoint();
        
        std::cout << "\n=== 所有测试通过! ===" << std::endl;
        
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "测试失败: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "测试失败: 未知异常" << std::endl;
        return 1;
    }
}