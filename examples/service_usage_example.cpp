#include "EndPoint/IEndPoint.h"
#include "Poco/OSP/BundleContext.h"
#include "Poco/OSP/ServiceRef.h"
#include "Poco/OSP/ServiceRegistry.h"
#include <iostream>
#include <memory>

using namespace UMPD::EndPoint;
using namespace Poco::OSP;

/**
 * 演示如何使用新的OSP服务架构获取和使用端口服务
 * 每种通信类型都作为独立的OSP服务注册：
 * - "UDP_UNICAST" 服务
 * - "UDP_MULTICAST" 服务  
 * - "TCP_SERVER" 服务
 * - "TCP_CLIENT" 服务
 */
class EndPointServiceExample {
private:
    BundleContext::Ptr context_;
    
public:
    EndPointServiceExample(BundleContext::Ptr context) : context_(context) {}
    
    /**
     * 获取指定类型的端口服务
     */
    IEndPointPtr getEndPointService(const std::string& serviceName) {
        ServiceRegistry& registry = context_->registry();
        
        // 查找服务
        ServiceRef::Ptr serviceRef = registry.findByName(serviceName);
        if (!serviceRef) {
            std::cout << "服务 " << serviceName << " 未找到" << std::endl;
            return nullptr;
        }
        
        // 获取服务实例
        IEndPointPtr endpoint = serviceRef->castedInstance<IEndPoint>();
        if (!endpoint) {
            std::cout << "无法转换服务 " << serviceName << " 到IEndPoint接口" << std::endl;
            return nullptr;
        }
        
        return endpoint;
    }
    
    /**
     * 使用UDP单播服务示例
     */
    void useUdpUnicastService() {
        std::cout << "=== 使用UDP_UNICAST服务 ===" << std::endl;
        
        IEndPointPtr udpUnicast = getEndPointService("UDP_UNICAST");
        if (!udpUnicast) return;
        
        // 配置端口
        EndPointConfig config;
        config.endPointId = 1001;
        config.endPointType = EndPointType::UDP_UNICAST;
        config.localAddress = "127.0.0.1";
        config.localPort = 8001;
        
        // 初始化和开启
        if (udpUnicast->initialize(config)) {
            std::cout << "UDP单播端口初始化成功" << std::endl;
            
            if (udpUnicast->open()) {
                std::cout << "UDP单播端口开启成功" << std::endl;
                
                // 发送数据
                std::vector<uint8_t> data = {0x01, 0x02, 0x03, 0x04};
                if (udpUnicast->send(data, "127.0.0.1:8002")) {
                    std::cout << "数据发送成功" << std::endl;
                }
                
                udpUnicast->close();
            }
        }
    }
    
    /**
     * 使用UDP组播服务示例
     */
    void useUdpMulticastService() {
        std::cout << "=== 使用UDP_MULTICAST服务 ===" << std::endl;
        
        IEndPointPtr udpMulticast = getEndPointService("UDP_MULTICAST");
        if (!udpMulticast) return;
        
        // 配置端口
        EndPointConfig config;
        config.endPointId = 1002;
        config.endPointType = EndPointType::UDP_MULTICAST;
        config.localAddress = "239.1.1.1";
        config.localPort = 8003;
        
        // 初始化和开启
        if (udpMulticast->initialize(config)) {
            std::cout << "UDP组播端口初始化成功" << std::endl;
            
            if (udpMulticast->open()) {
                std::cout << "UDP组播端口开启成功" << std::endl;
                
                // 运行时修改组播地址
                if (udpMulticast->setExtensionParam("multicast_group", "239.1.1.2", true)) {
                    std::cout << "组播地址动态修改成功" << std::endl;
                }
                
                udpMulticast->close();
            }
        }
    }
    
    /**
     * 使用TCP服务器服务示例
     */
    void useTcpServerService() {
        std::cout << "=== 使用TCP_SERVER服务 ===" << std::endl;
        
        IEndPointPtr tcpServer = getEndPointService("TCP_SERVER");
        if (!tcpServer) return;
        
        // 配置端口
        EndPointConfig config;
        config.endPointId = 1003;
        config.endPointType = EndPointType::TCP_SERVER;
        config.localAddress = "127.0.0.1";
        config.localPort = 8004;
        
        // 初始化和开启
        if (tcpServer->initialize(config)) {
            std::cout << "TCP服务器端口初始化成功" << std::endl;
            
            if (tcpServer->open()) {
                std::cout << "TCP服务器端口开启成功，等待连接..." << std::endl;
                tcpServer->close();
            }
        }
    }
    
    /**
     * 列出所有可用的端口服务
     */
    void listAvailableServices() {
        std::cout << "=== 可用的端口服务 ===" << std::endl;
        
        std::vector<std::string> serviceNames = {
            "UDP_UNICAST", "UDP_MULTICAST", "TCP_SERVER", "TCP_CLIENT"
        };
        
        ServiceRegistry& registry = context_->registry();
        
        for (const auto& serviceName : serviceNames) {
            ServiceRef::Ptr serviceRef = registry.findByName(serviceName);
            if (serviceRef) {
                std::cout << "✓ " << serviceName << " 服务可用" << std::endl;
                
                // 显示服务属性
                const Properties& props = serviceRef->properties();
                std::string endpointType = props.get("endpoint.type", "unknown");
                std::cout << "  类型: " << endpointType << std::endl;
            } else {
                std::cout << "✗ " << serviceName << " 服务不可用" << std::endl;
            }
        }
    }
};

// 主函数示例（实际使用中这会在OSP应用程序中调用）
void demonstrateEndPointServices(BundleContext::Ptr context) {
    EndPointServiceExample example(context);
    
    // 列出可用服务
    example.listAvailableServices();
    
    // 使用各种服务
    example.useUdpUnicastService();
    example.useUdpMulticastService();
    example.useTcpServerService();
}