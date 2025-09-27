#include "UdpEndPoint.h"
#include "Poco/Net/NetException.h"
#include "Poco/Net/SocketAddress.h"
#include "Poco/Exception.h"
#include <iostream>

namespace UMPD {
namespace EndPoint {
namespace UDP {

// ===== UdpUnicastEndPoint 实现 =====

UdpUnicastEndPoint::UdpUnicastEndPoint() 
    : shouldStop_(false) {
}

UdpUnicastEndPoint::~UdpUnicastEndPoint() {
    close();
}

bool UdpUnicastEndPoint::initialize(const EndPointConfig& config) {
    try {
        std::lock_guard<std::mutex> lock(configMutex_);
        config_ = config;
        
        // 解析本地端点
        std::string address;
        int port;
        if (!config.parseNetworkEndpoint(address, port)) {
            setState(EndPointState::ERROR);
            return false;
        }
        
        localAddress_ = Poco::Net::SocketAddress(address, port);
        setState(EndPointState::CLOSED);
        return true;
        
    } catch (const Poco::Exception& e) {
        setState(EndPointState::ERROR);
        notifyEvent(NetworkEvent::createErrorEvent(config.endPointId, 
            "UDP Unicast initialize failed: " + e.displayText()));
        return false;
    }
}

bool UdpUnicastEndPoint::open() {
    try {
        if (getState() != EndPointState::CLOSED) {
            return false;
        }
        
        // 创建UDP socket
        socket_ = std::make_unique<Poco::Net::DatagramSocket>();
        socket_->bind(localAddress_);
        
        // 设置socket选项
        auto config = getConfigSafe();
        socket_->setReuseAddress(true);
        socket_->setReusePort(false);
        
        // 启动接收线程
        shouldStop_ = false;
        receiveThread_ = std::make_unique<Poco::Thread>();
        receiveThread_->start(*this);
        
        setState(EndPointState::OPENED);
        return true;
        
    } catch (const Poco::Exception& e) {
        setState(EndPointState::ERROR);
        notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
            "UDP Unicast open failed: " + e.displayText()));
        cleanup();
        return false;
    }
}

bool UdpUnicastEndPoint::close() {
    try {
        shouldStop_ = true;
        
        // 等待接收线程结束
        if (receiveThread_ && receiveThread_->isRunning()) {
            if (socket_) {
                socket_->close();
            }
            receiveThread_->join();
        }
        
        cleanup();
        setState(EndPointState::CLOSED);
        return true;
        
    } catch (const Poco::Exception& e) {
        setState(EndPointState::ERROR);
        notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
            "UDP Unicast close failed: " + e.displayText()));
        return false;
    }
}

bool UdpUnicastEndPoint::send(const std::vector<uint8_t>& data, const std::string& target) {
    try {
        if (getState() != EndPointState::OPENED || !socket_) {
            return false;
        }
        
        if (target.empty()) {
            return false;  // UDP需要明确的目标地址
        }
        
        // 解析目标地址
        size_t colonPos = target.find(':');
        if (colonPos == std::string::npos) {
            return false;
        }
        
        std::string targetAddr = target.substr(0, colonPos);
        int targetPort = std::stoi(target.substr(colonPos + 1));
        
        Poco::Net::SocketAddress targetAddress(targetAddr, targetPort);
        
        // 发送数据
        int sent = socket_->sendTo(data.data(), data.size(), targetAddress);
        
        if (sent > 0) {
            updateSentStats(sent);
            return true;
        }
        
        return false;
        
    } catch (const Poco::Exception& e) {
        notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
            "UDP Unicast send failed: " + e.displayText()));
        return false;
    } catch (const std::exception& e) {
        notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
            "UDP Unicast send failed: " + std::string(e.what())));
        return false;
    }
}

void UdpUnicastEndPoint::run() {
    receiveLoop();
}

void UdpUnicastEndPoint::receiveLoop() {
    const size_t bufferSize = 4096;
    std::vector<uint8_t> buffer(bufferSize);
    Poco::Net::SocketAddress senderAddr;
    
    while (!shouldStop_ && socket_) {
        try {
            // 设置接收超时
            socket_->setReceiveTimeout(Poco::Timespan(1, 0)); // 1秒超时
            
            int received = socket_->receiveFrom(buffer.data(), bufferSize, senderAddr);
            
            if (received > 0) {
                // 构造源信息
                std::string sourceInfo = senderAddr.host().toString() + ":" + 
                                       std::to_string(senderAddr.port());
                
                // 创建数据事件
                std::vector<uint8_t> data(buffer.begin(), buffer.begin() + received);
                NetworkEvent event = NetworkEvent::createDataEvent(
                    getEndPointId(), sourceInfo, data);
                
                notifyEvent(event);
                updateReceivedStats(received);
            }
            
        } catch (const Poco::TimeoutException&) {
            // 超时是正常的，继续循环
            continue;
        } catch (const Poco::Exception& e) {
            if (!shouldStop_) {
                notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
                    "UDP Unicast receive failed: " + e.displayText()));
            }
            break;
        }
    }
}

void UdpUnicastEndPoint::cleanup() {
    if (socket_) {
        try {
            socket_->close();
        } catch (...) {
            // 忽略关闭异常
        }
        socket_.reset();
    }
    
    receiveThread_.reset();
}

// ===== UdpMulticastEndPoint 实现 =====

UdpMulticastEndPoint::UdpMulticastEndPoint() 
    : shouldStop_(false)
    , joinedGroup_(false)
    , multicastGroupChanged_(false)
    , ttlChanged_(false)
    , loopbackChanged_(false) {
}

UdpMulticastEndPoint::~UdpMulticastEndPoint() {
    close();
}

bool UdpMulticastEndPoint::initialize(const EndPointConfig& config) {
    try {
        std::lock_guard<std::mutex> lock(configMutex_);
        config_ = config;
        
        // 解析本地端点
        std::string address;
        int port;
        if (!config.parseNetworkEndpoint(address, port)) {
            setState(EndPointState::ERROR);
            return false;
        }
        
        localAddress_ = Poco::Net::SocketAddress(address, port);
        
        // 解析组播地址
        std::string multicastGroup = config.getMulticastGroup();
        if (multicastGroup.empty()) {
            setState(EndPointState::ERROR);
            return false;
        }
        
        multicastAddress_ = Poco::Net::SocketAddress(multicastGroup, port);
        setState(EndPointState::CLOSED);
        return true;
        
    } catch (const Poco::Exception& e) {
        setState(EndPointState::ERROR);
        notifyEvent(NetworkEvent::createErrorEvent(config.endPointId, 
            "UDP Multicast initialize failed: " + e.displayText()));
        return false;
    }
}

bool UdpMulticastEndPoint::open() {
    try {
        if (getState() != EndPointState::CLOSED) {
            return false;
        }
        
        // 创建组播socket
        socket_ = std::make_unique<Poco::Net::MulticastSocket>();
        socket_->bind(localAddress_);
        
        // 设置socket选项
        auto config = getConfigSafe();
        socket_->setReuseAddress(true);
        socket_->setLoopback(config.isLoopback());
        socket_->setTimeToLive(config.getTTL());
        
        // 加入组播组
        if (!joinMulticastGroup()) {
            cleanup();
            setState(EndPointState::ERROR);
            return false;
        }
        
        // 启动接收线程
        shouldStop_ = false;
        receiveThread_ = std::make_unique<Poco::Thread>();
        receiveThread_->start(*this);
        
        setState(EndPointState::OPENED);
        return true;
        
    } catch (const Poco::Exception& e) {
        setState(EndPointState::ERROR);
        notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
            "UDP Multicast open failed: " + e.displayText()));
        cleanup();
        return false;
    }
}

bool UdpMulticastEndPoint::close() {
    try {
        shouldStop_ = true;
        
        // 离开组播组
        leaveMulticastGroup();
        
        // 等待接收线程结束
        if (receiveThread_ && receiveThread_->isRunning()) {
            if (socket_) {
                socket_->close();
            }
            receiveThread_->join();
        }
        
        cleanup();
        setState(EndPointState::CLOSED);
        return true;
        
    } catch (const Poco::Exception& e) {
        setState(EndPointState::ERROR);
        notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
            "UDP Multicast close failed: " + e.displayText()));
        return false;
    }
}

bool UdpMulticastEndPoint::send(const std::vector<uint8_t>& data, const std::string& target) {
    try {
        if (getState() != EndPointState::OPENED || !socket_) {
            return false;
        }
        
        // 组播发送到组播地址
        int sent = socket_->sendTo(data.data(), data.size(), multicastAddress_);
        
        if (sent > 0) {
            updateSentStats(sent);
            return true;
        }
        
        return false;
        
    } catch (const Poco::Exception& e) {
        notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
            "UDP Multicast send failed: " + e.displayText()));
        return false;
    }
}

void UdpMulticastEndPoint::run() {
    receiveLoop();
}

void UdpMulticastEndPoint::receiveLoop() {
    const size_t bufferSize = 4096;
    std::vector<uint8_t> buffer(bufferSize);
    Poco::Net::SocketAddress senderAddr;
    
    while (!shouldStop_ && socket_) {
        try {
            // 设置接收超时
            socket_->setReceiveTimeout(Poco::Timespan(1, 0)); // 1秒超时
            
            int received = socket_->receiveFrom(buffer.data(), bufferSize, senderAddr);
            
            if (received > 0) {
                // 构造源信息
                std::string sourceInfo = senderAddr.host().toString() + ":" + 
                                       std::to_string(senderAddr.port());
                
                // 创建数据事件
                std::vector<uint8_t> data(buffer.begin(), buffer.begin() + received);
                NetworkEvent event = NetworkEvent::createDataEvent(
                    getEndPointId(), sourceInfo, data);
                
                notifyEvent(event);
                updateReceivedStats(received);
            }
            
        } catch (const Poco::TimeoutException&) {
            // 超时是正常的，继续循环
            continue;
        } catch (const Poco::Exception& e) {
            if (!shouldStop_) {
                notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
                    "UDP Multicast receive failed: " + e.displayText()));
            }
            break;
        }
    }
}

void UdpMulticastEndPoint::cleanup() {
    if (socket_) {
        try {
            socket_->close();
        } catch (...) {
            // 忽略关闭异常
        }
        socket_.reset();
    }
    
    receiveThread_.reset();
    joinedGroup_ = false;
}

bool UdpMulticastEndPoint::joinMulticastGroup() {
    try {
        if (socket_ && !joinedGroup_) {
            socket_->joinGroup(multicastAddress_.host());
            joinedGroup_ = true;
            return true;
        }
        return false;
    } catch (const Poco::Exception& e) {
        notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
            "Join multicast group failed: " + e.displayText()));
        return false;
    }
}

void UdpMulticastEndPoint::leaveMulticastGroup() {
    try {
        if (socket_ && joinedGroup_) {
            socket_->leaveGroup(multicastAddress_.host());
            joinedGroup_ = false;
        }
    } catch (const Poco::Exception& e) {
        notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
            "Leave multicast group failed: " + e.displayText()));
    }
}

bool UdpMulticastEndPoint::onExtensionParamChanged(const std::string& key, 
                                                  const std::string& oldValue, 
                                                  const std::string& newValue) {
    // 标记相关参数已变更
    if (key == "multicast_group") {
        multicastGroupChanged_ = true;
        return true;
    } else if (key == "ttl") {
        ttlChanged_ = true;
        return true;
    } else if (key == "loopback") {
        loopbackChanged_ = true;
        return true;
    }
    
    // 其他参数由基类处理
    return BaseEndPoint::onExtensionParamChanged(key, oldValue, newValue);
}

bool UdpMulticastEndPoint::onApplyExtensionChanges() {
    bool success = true;
    
    // 只有在端口开启状态下才应用变更
    if (getState() != EndPointState::OPENED || !socket_) {
        // 清理变更标记
        multicastGroupChanged_ = false;
        ttlChanged_ = false;
        loopbackChanged_ = false;
        return true; // 端口未开启时，参数将在下次open时生效
    }
    
    try {
        auto config = getConfigSafe();
        
        // 处理组播地址变更
        if (multicastGroupChanged_) {
            // 离开旧组播组
            if (joinedGroup_) {
                socket_->leaveGroup(multicastAddress_.host());
                joinedGroup_ = false;
            }
            
            // 更新组播地址
            std::string newGroup = config.getMulticastGroup();
            if (!newGroup.empty()) {
                multicastAddress_ = Poco::Net::SocketAddress(newGroup, multicastAddress_.port());
                
                // 加入新组播组
                socket_->joinGroup(multicastAddress_.host());
                joinedGroup_ = true;
            } else {
                success = false;
            }
            
            multicastGroupChanged_ = false;
        }
        
        // 处理TTL变更
        if (ttlChanged_) {
            socket_->setTimeToLive(config.getTTL());
            ttlChanged_ = false;
        }
        
        // 处理回环设置变更
        if (loopbackChanged_) {
            socket_->setLoopback(config.isLoopback());
            loopbackChanged_ = false;
        }
        
    } catch (const Poco::Exception& e) {
        notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
            "Apply extension changes failed: " + e.displayText()));
        success = false;
    }
    
    return success;
}

} // namespace UDP
} // namespace EndPoint
} // namespace UMPD