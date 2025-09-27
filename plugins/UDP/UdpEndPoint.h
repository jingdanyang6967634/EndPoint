#pragma once

#include "EndPoint/BaseEndPoint.h"
#include "Poco/Net/DatagramSocket.h"
#include "Poco/Net/MulticastSocket.h"
#include "Poco/Net/SocketAddress.h"
#include "Poco/Thread.h"
#include "Poco/Runnable.h"
#include <atomic>
#include <memory>

namespace UMPD {
namespace EndPoint {
namespace UDP {

// UDP单播端口实现
class UdpUnicastEndPoint : public BaseEndPoint, public Poco::Runnable {
public:
    UdpUnicastEndPoint();
    virtual ~UdpUnicastEndPoint();
    
    // IEndPoint接口实现
    bool initialize(const EndPointConfig& config) override;
    bool open() override;
    bool close() override;
    bool send(const std::vector<uint8_t>& data, const std::string& target = "") override;
    
    // Poco::Runnable接口实现
    void run() override;

private:
    void receiveLoop();
    void cleanup();
    
private:
    std::unique_ptr<Poco::Net::DatagramSocket> socket_;
    std::unique_ptr<Poco::Thread> receiveThread_;
    std::atomic<bool> shouldStop_;
    Poco::Net::SocketAddress localAddress_;
};

// UDP组播端口实现
class UdpMulticastEndPoint : public BaseEndPoint, public Poco::Runnable {
public:
    UdpMulticastEndPoint();
    virtual ~UdpMulticastEndPoint();
    
    // IEndPoint接口实现
    bool initialize(const EndPointConfig& config) override;
    bool open() override;
    bool close() override;
    bool send(const std::vector<uint8_t>& data, const std::string& target = "") override;
    
    // Poco::Runnable接口实现
    void run() override;
    
    // 扩展参数变更处理
    bool onExtensionParamChanged(const std::string& key, 
                                const std::string& oldValue, 
                                const std::string& newValue) override;
    bool onApplyExtensionChanges() override;

private:
    void receiveLoop();
    void cleanup();
    bool joinMulticastGroup();
    void leaveMulticastGroup();
    
private:
    std::unique_ptr<Poco::Net::MulticastSocket> socket_;
    std::unique_ptr<Poco::Thread> receiveThread_;
    std::atomic<bool> shouldStop_;
    Poco::Net::SocketAddress localAddress_;
    Poco::Net::SocketAddress multicastAddress_;
    bool joinedGroup_;
    
    // 扩展参数变更跟踪
    bool multicastGroupChanged_;
    bool ttlChanged_;
    bool loopbackChanged_;
};

} // namespace UDP
} // namespace EndPoint
} // namespace UMPD