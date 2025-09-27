#pragma once

#include "EndPoint/BaseEndPoint.h"
#include "Poco/Net/ServerSocket.h"
#include "Poco/Net/StreamSocket.h"
#include "Poco/Net/SocketAddress.h"
#include "Poco/Net/SocketReactor.h"
#include "Poco/Net/SocketAcceptor.h"
#include "Poco/Net/SocketNotification.h"
#include "Poco/Thread.h"
#include "Poco/Runnable.h"
#include <atomic>
#include <memory>
#include <map>
#include <mutex>

namespace UMPD {
namespace EndPoint {
namespace TCP {

// TCP服务端端口实现
class TcpServerEndPoint : public BaseEndPoint, public Poco::Runnable {
public:
    TcpServerEndPoint();
    virtual ~TcpServerEndPoint();
    
    // IEndPoint接口实现
    bool initialize(const EndPointConfig& config) override;
    bool open() override;
    bool close() override;
    bool send(const std::vector<uint8_t>& data, const std::string& target = "") override;
    
    // Poco::Runnable接口实现
    void run() override;

private:
    class ClientHandler;
    
    void acceptLoop();
    void cleanup();
    void handleNewClient(Poco::Net::StreamSocket& clientSocket);
    void removeClient(const std::string& clientId);
    std::string generateClientId(const Poco::Net::SocketAddress& address);
    
private:
    std::unique_ptr<Poco::Net::ServerSocket> serverSocket_;
    std::unique_ptr<Poco::Thread> acceptThread_;
    std::atomic<bool> shouldStop_;
    Poco::Net::SocketAddress localAddress_;
    
    // 客户端管理
    std::map<std::string, std::unique_ptr<ClientHandler>> clients_;
    mutable std::mutex clientsMutex_;
};

// TCP客户端端口实现
class TcpClientEndPoint : public BaseEndPoint, public Poco::Runnable {
public:
    TcpClientEndPoint();
    virtual ~TcpClientEndPoint();
    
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
    bool connectToServer();
    void handleConnectionLost();
    
private:
    std::unique_ptr<Poco::Net::StreamSocket> socket_;
    std::unique_ptr<Poco::Thread> receiveThread_;
    std::atomic<bool> shouldStop_;
    Poco::Net::SocketAddress localAddress_;
    Poco::Net::SocketAddress remoteAddress_;
    std::atomic<bool> connected_;
};

// 客户端处理器类 - TCP服务端用
class TcpServerEndPoint::ClientHandler : public Poco::Runnable {
public:
    ClientHandler(const std::string& clientId, 
                 Poco::Net::StreamSocket socket,
                 TcpServerEndPoint* server);
    virtual ~ClientHandler();
    
    void run() override;
    bool send(const std::vector<uint8_t>& data);
    void stop();
    const std::string& getClientId() const { return clientId_; }
    
private:
    void receiveLoop();
    
private:
    std::string clientId_;
    Poco::Net::StreamSocket socket_;
    TcpServerEndPoint* server_;
    std::unique_ptr<Poco::Thread> thread_;
    std::atomic<bool> shouldStop_;
    std::mutex sendMutex_;
};

} // namespace TCP
} // namespace EndPoint
} // namespace UMPD