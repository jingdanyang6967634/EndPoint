#include "TcpEndPoint.h"
#include "Poco/Net/NetException.h"
#include "Poco/Exception.h"
#include <iostream>
#include <sstream>

namespace UMPD {
namespace EndPoint {
namespace TCP {

// ===== TcpServerEndPoint 实现 =====

TcpServerEndPoint::TcpServerEndPoint() 
    : shouldStop_(false) {
}

TcpServerEndPoint::~TcpServerEndPoint() {
    close();
}

bool TcpServerEndPoint::initialize(const EndPointConfig& config) {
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
            "TCP Server initialize failed: " + e.displayText()));
        return false;
    }
}

bool TcpServerEndPoint::open() {
    try {
        if (getState() != EndPointState::CLOSED) {
            return false;
        }
        
        // 创建服务端socket
        serverSocket_ = std::make_unique<Poco::Net::ServerSocket>();
        serverSocket_->bind(localAddress_);
        
        auto config = getConfigSafe();
        int maxConnections = config.getMaxConnections();
        serverSocket_->listen(maxConnections);
        
        // 启动接受连接线程
        shouldStop_ = false;
        acceptThread_ = std::make_unique<Poco::Thread>();
        acceptThread_->start(*this);
        
        setState(EndPointState::OPENED);
        return true;
        
    } catch (const Poco::Exception& e) {
        setState(EndPointState::ERROR);
        notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
            "TCP Server open failed: " + e.displayText()));
        cleanup();
        return false;
    }
}

bool TcpServerEndPoint::close() {
    try {
        shouldStop_ = true;
        
        // 关闭所有客户端连接
        {
            std::lock_guard<std::mutex> lock(clientsMutex_);
            for (auto& pair : clients_) {
                pair.second->stop();
            }
            clients_.clear();
        }
        
        // 等待接受线程结束
        if (acceptThread_ && acceptThread_->isRunning()) {
            if (serverSocket_) {
                serverSocket_->close();
            }
            acceptThread_->join();
        }
        
        cleanup();
        setState(EndPointState::CLOSED);
        return true;
        
    } catch (const Poco::Exception& e) {
        setState(EndPointState::ERROR);
        notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
            "TCP Server close failed: " + e.displayText()));
        return false;
    }
}

bool TcpServerEndPoint::send(const std::vector<uint8_t>& data, const std::string& target) {
    try {
        if (getState() != EndPointState::OPENED) {
            return false;
        }
        
        std::lock_guard<std::mutex> lock(clientsMutex_);
        
        if (target.empty()) {
            // 广播到所有客户端
            bool success = true;
            for (auto& pair : clients_) {
                if (!pair.second->send(data)) {
                    success = false;
                }
            }
            if (success && !clients_.empty()) {
                updateSentStats(data.size() * clients_.size());
            }
            return success;
        } else {
            // 发送到指定客户端
            auto it = clients_.find(target);
            if (it != clients_.end()) {
                bool success = it->second->send(data);
                if (success) {
                    updateSentStats(data.size());
                }
                return success;
            }
        }
        
        return false;
        
    } catch (const std::exception& e) {
        notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
            "TCP Server send failed: " + std::string(e.what())));
        return false;
    }
}

void TcpServerEndPoint::run() {
    acceptLoop();
}

void TcpServerEndPoint::acceptLoop() {
    while (!shouldStop_ && serverSocket_) {
        try {
            // 设置接受超时
            serverSocket_->setReceiveTimeout(Poco::Timespan(1, 0)); // 1秒超时
            
            Poco::Net::StreamSocket clientSocket = serverSocket_->acceptConnection();
            handleNewClient(clientSocket);
            
        } catch (const Poco::TimeoutException&) {
            // 超时是正常的，继续循环
            continue;
        } catch (const Poco::Exception& e) {
            if (!shouldStop_) {
                notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
                    "TCP Server accept failed: " + e.displayText()));
            }
            break;
        }
    }
}

void TcpServerEndPoint::cleanup() {
    if (serverSocket_) {
        try {
            serverSocket_->close();
        } catch (...) {
            // 忽略关闭异常
        }
        serverSocket_.reset();
    }
    
    acceptThread_.reset();
}

void TcpServerEndPoint::handleNewClient(Poco::Net::StreamSocket& clientSocket) {
    try {
        std::string clientId = generateClientId(clientSocket.peerAddress());
        
        auto clientHandler = std::make_unique<ClientHandler>(clientId, clientSocket, this);
        
        {
            std::lock_guard<std::mutex> lock(clientsMutex_);
            clients_[clientId] = std::move(clientHandler);
        }
        
        // 通知新客户端连接（这里可以扩展事件类型）
        // notifyEvent(NetworkEvent::createDataEvent(getEndPointId(), clientId, {}));
        
    } catch (const Poco::Exception& e) {
        notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
            "Handle new client failed: " + e.displayText()));
    }
}

void TcpServerEndPoint::removeClient(const std::string& clientId) {
    std::lock_guard<std::mutex> lock(clientsMutex_);
    clients_.erase(clientId);
}

std::string TcpServerEndPoint::generateClientId(const Poco::Net::SocketAddress& address) {
    std::ostringstream oss;
    oss << address.host().toString() << ":" << address.port();
    return oss.str();
}

// ===== TcpClientEndPoint 实现 =====

TcpClientEndPoint::TcpClientEndPoint() 
    : shouldStop_(false)
    , connected_(false) {
}

TcpClientEndPoint::~TcpClientEndPoint() {
    close();
}

bool TcpClientEndPoint::initialize(const EndPointConfig& config) {
    try {
        std::lock_guard<std::mutex> lock(configMutex_);
        config_ = config;
        
        // 解析本地端点
        std::string localAddr;
        int localPort;
        if (!config.parseNetworkEndpoint(localAddr, localPort)) {
            setState(EndPointState::ERROR);
            return false;
        }
        
        localAddress_ = Poco::Net::SocketAddress(localAddr, localPort);
        
        // 这里需要从配置中获取远程地址，暂时使用扩展参数
        std::string remoteEndpoint = config.getExtParam("remote_endpoint");
        if (remoteEndpoint.empty()) {
            setState(EndPointState::ERROR);
            return false;
        }
        
        // 解析远程端点
        size_t colonPos = remoteEndpoint.find(':');
        if (colonPos == std::string::npos) {
            setState(EndPointState::ERROR);
            return false;
        }
        
        std::string remoteAddr = remoteEndpoint.substr(0, colonPos);
        int remotePort = std::stoi(remoteEndpoint.substr(colonPos + 1));
        remoteAddress_ = Poco::Net::SocketAddress(remoteAddr, remotePort);
        
        setState(EndPointState::CLOSED);
        return true;
        
    } catch (const Poco::Exception& e) {
        setState(EndPointState::ERROR);
        notifyEvent(NetworkEvent::createErrorEvent(config.endPointId, 
            "TCP Client initialize failed: " + e.displayText()));
        return false;
    } catch (const std::exception& e) {
        setState(EndPointState::ERROR);
        notifyEvent(NetworkEvent::createErrorEvent(config.endPointId, 
            "TCP Client initialize failed: " + std::string(e.what())));
        return false;
    }
}

bool TcpClientEndPoint::open() {
    try {
        if (getState() != EndPointState::CLOSED) {
            return false;
        }
        
        if (!connectToServer()) {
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
            "TCP Client open failed: " + e.displayText()));
        cleanup();
        return false;
    }
}

bool TcpClientEndPoint::close() {
    try {
        shouldStop_ = true;
        connected_ = false;
        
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
            "TCP Client close failed: " + e.displayText()));
        return false;
    }
}

bool TcpClientEndPoint::send(const std::vector<uint8_t>& data, const std::string& target) {
    try {
        if (getState() != EndPointState::OPENED || !socket_ || !connected_) {
            return false;
        }
        
        int sent = socket_->sendBytes(data.data(), data.size());
        
        if (sent > 0) {
            updateSentStats(sent);
            return true;
        }
        
        return false;
        
    } catch (const Poco::Exception& e) {
        handleConnectionLost();
        notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
            "TCP Client send failed: " + e.displayText()));
        return false;
    }
}

void TcpClientEndPoint::run() {
    receiveLoop();
}

void TcpClientEndPoint::receiveLoop() {
    const size_t bufferSize = 4096;
    std::vector<uint8_t> buffer(bufferSize);
    
    while (!shouldStop_ && socket_ && connected_) {
        try {
            // 设置接收超时
            socket_->setReceiveTimeout(Poco::Timespan(1, 0)); // 1秒超时
            
            int received = socket_->receiveBytes(buffer.data(), bufferSize);
            
            if (received > 0) {
                // 构造源信息
                std::string sourceInfo = remoteAddress_.host().toString() + ":" + 
                                       std::to_string(remoteAddress_.port());
                
                // 创建数据事件
                std::vector<uint8_t> data(buffer.begin(), buffer.begin() + received);
                NetworkEvent event = NetworkEvent::createDataEvent(
                    getEndPointId(), sourceInfo, data);
                
                notifyEvent(event);
                updateReceivedStats(received);
            } else if (received == 0) {
                // 连接关闭
                handleConnectionLost();
                break;
            }
            
        } catch (const Poco::TimeoutException&) {
            // 超时是正常的，继续循环
            continue;
        } catch (const Poco::Exception& e) {
            if (!shouldStop_) {
                handleConnectionLost();
                notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
                    "TCP Client receive failed: " + e.displayText()));
            }
            break;
        }
    }
}

void TcpClientEndPoint::cleanup() {
    if (socket_) {
        try {
            socket_->close();
        } catch (...) {
            // 忽略关闭异常
        }
        socket_.reset();
    }
    
    receiveThread_.reset();
    connected_ = false;
}

bool TcpClientEndPoint::connectToServer() {
    try {
        socket_ = std::make_unique<Poco::Net::StreamSocket>();
        
        auto config = getConfigSafe();
        int timeout = config.getTimeout();
        socket_->setReceiveTimeout(Poco::Timespan(timeout, 0));
        socket_->setSendTimeout(Poco::Timespan(timeout, 0));
        
        socket_->connect(remoteAddress_);
        connected_ = true;
        return true;
        
    } catch (const Poco::Exception& e) {
        notifyEvent(NetworkEvent::createErrorEvent(getEndPointId(), 
            "Connect to server failed: " + e.displayText()));
        connected_ = false;
        return false;
    }
}

void TcpClientEndPoint::handleConnectionLost() {
    connected_ = false;
    setState(EndPointState::ERROR);
}

// ===== ClientHandler 实现 =====

TcpServerEndPoint::ClientHandler::ClientHandler(const std::string& clientId, 
                                               Poco::Net::StreamSocket socket,
                                               TcpServerEndPoint* server)
    : clientId_(clientId)
    , socket_(socket)
    , server_(server)
    , shouldStop_(false) {
    
    thread_ = std::make_unique<Poco::Thread>();
    thread_->start(*this);
}

TcpServerEndPoint::ClientHandler::~ClientHandler() {
    stop();
}

void TcpServerEndPoint::ClientHandler::run() {
    receiveLoop();
}

bool TcpServerEndPoint::ClientHandler::send(const std::vector<uint8_t>& data) {
    try {
        std::lock_guard<std::mutex> lock(sendMutex_);
        if (shouldStop_) {
            return false;
        }
        
        int sent = socket_.sendBytes(data.data(), data.size());
        return sent > 0;
        
    } catch (const Poco::Exception& e) {
        // 发送失败，可能连接已断开
        return false;
    }
}

void TcpServerEndPoint::ClientHandler::stop() {
    shouldStop_ = true;
    
    if (thread_ && thread_->isRunning()) {
        try {
            socket_.close();
        } catch (...) {
            // 忽略异常
        }
        thread_->join();
    }
    
    thread_.reset();
}

void TcpServerEndPoint::ClientHandler::receiveLoop() {
    const size_t bufferSize = 4096;
    std::vector<uint8_t> buffer(bufferSize);
    
    while (!shouldStop_) {
        try {
            // 设置接收超时
            socket_.setReceiveTimeout(Poco::Timespan(1, 0)); // 1秒超时
            
            int received = socket_.receiveBytes(buffer.data(), bufferSize);
            
            if (received > 0) {
                // 创建数据事件
                std::vector<uint8_t> data(buffer.begin(), buffer.begin() + received);
                NetworkEvent event = NetworkEvent::createDataEvent(
                    server_->getEndPointId(), clientId_, data);
                
                server_->notifyEvent(event);
                server_->updateReceivedStats(received);
            } else if (received == 0) {
                // 客户端断开连接
                break;
            }
            
        } catch (const Poco::TimeoutException&) {
            // 超时是正常的，继续循环
            continue;
        } catch (const Poco::Exception& e) {
            if (!shouldStop_) {
                server_->notifyEvent(NetworkEvent::createErrorEvent(
                    server_->getEndPointId(), 
                    "Client " + clientId_ + " receive failed: " + e.displayText()));
            }
            break;
        }
    }
    
    // 从服务器移除此客户端
    server_->removeClient(clientId_);
}

} // namespace TCP
} // namespace EndPoint
} // namespace UMPD