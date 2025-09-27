#pragma once

#include <string>
#include <vector>
#include <map>
#include <cstdint>

namespace UMPD {
namespace EndPoint {

// 端口类型枚举 - 严格按照通信连接类型划分规范
enum class EndPointType : uint16_t {
    // TCP类型
    TCP_SERVER = 1,
    TCP_CLIENT = 2,
    
    // UDP类型  
    UDP_UNICAST = 3,
    UDP_MULTICAST = 4,
    
    // 串口类型
    SERIAL_PORT = 5,
    
    // ZMQ类型（未来扩展）
    ZMQ_REQ = 10,        // Request
    ZMQ_REP = 11,        // Reply
    ZMQ_PUB = 12,        // Publisher
    ZMQ_SUB = 13,        // Subscriber
    ZMQ_PUSH = 14,       // Push
    ZMQ_PULL = 15,       // Pull
    ZMQ_DEALER = 16,     // Dealer
    ZMQ_ROUTER = 17      // Router
};

// 端口状态枚举 - 简化为开启/关闭
enum class EndPointState : uint8_t {
    CLOSED = 0,     // 关闭状态
    OPENED = 1,     // 开启状态
    ERROR = 2       // 错误状态
};

// 网络事件类型 - 简化版本
enum class NetworkEventType : uint8_t {
    DATA_RECEIVED = 1,    // 数据接收
    ERROR_OCCURRED = 2    // 错误发生
};

// 统一的网络事件结构 - 优化版本
struct NetworkEvent {
    NetworkEventType type;          // 事件类型
    uint16_t endPointId;           // 端口ID（自然数序号）
    std::string sourceInfo;        // 源信息（地址:端口 或 串口设备名）
    std::vector<uint8_t> payload;  // 统一载荷（数据内容或错误消息）
    
    // 构造函数
    NetworkEvent(NetworkEventType t, uint16_t epId) 
        : type(t), endPointId(epId) {}
    
    // 便利方法 - 数据事件
    static NetworkEvent createDataEvent(uint16_t endPointId, 
                                       const std::string& source,
                                       const std::vector<uint8_t>& data) {
        NetworkEvent event(NetworkEventType::DATA_RECEIVED, endPointId);
        event.sourceInfo = source;
        event.payload = data;
        return event;
    }
    
    // 便利方法 - 错误事件
    static NetworkEvent createErrorEvent(uint16_t endPointId, 
                                        const std::string& errorMsg) {
        NetworkEvent event(NetworkEventType::ERROR_OCCURRED, endPointId);
        event.sourceInfo = "";  // 错误事件可能没有源信息
        event.payload = std::vector<uint8_t>(errorMsg.begin(), errorMsg.end());
        return event;
    }
    
    // 获取错误消息
    std::string getErrorMessage() const {
        if (type == NetworkEventType::ERROR_OCCURRED) {
            return std::string(payload.begin(), payload.end());
        }
        return "";
    }
    
    // 获取数据内容
    const std::vector<uint8_t>& getData() const {
        return payload;
    }
    
    // 解析源信息 - 网络类型
    bool parseNetworkSource(std::string& address, int& port) const {
        size_t colonPos = sourceInfo.find(':');
        if (colonPos != std::string::npos) {
            address = sourceInfo.substr(0, colonPos);
            try {
                port = std::stoi(sourceInfo.substr(colonPos + 1));
                return true;
            } catch (...) {
                return false;
            }
        }
        return false;
    }
    
    // 解析源信息 - 串口类型
    std::string getSerialSource() const {
        return sourceInfo;  // 串口直接返回设备名
    }
};

// 端口配置结构 - 按照通信端口配置设计规范
struct EndPointConfig {
    uint16_t endPointId;               // 端口ID（自然数序号）
    EndPointType endPointType;         // 端口类型
    std::string localEndpoint;         // 本地端点（统一格式）
    
    // 扩展参数 - 支持各种通信方式的特殊配置
    std::map<std::string, std::string> extensionParams;
    
    // 便利方法
    std::string getExtParam(const std::string& key, const std::string& defaultValue = "") const {
        auto it = extensionParams.find(key);
        return (it != extensionParams.end()) ? it->second : defaultValue;
    }
    
    void setExtParam(const std::string& key, const std::string& value) {
        extensionParams[key] = value;
    }
    
    // 解析本地端点信息 - 网络类型
    bool parseNetworkEndpoint(std::string& address, int& port) const {
        size_t colonPos = localEndpoint.find(':');
        if (colonPos != std::string::npos) {
            address = localEndpoint.substr(0, colonPos);
            try {
                port = std::stoi(localEndpoint.substr(colonPos + 1));
                return true;
            } catch (...) {
                return false;
            }
        }
        // 如果没有冒号，可能是只有地址的情况
        address = localEndpoint;
        port = 0;
        return false;
    }
    
    // 获取串口设备名
    std::string getSerialDevice() const {
        return localEndpoint;  // 串口直接返回设备路径
    }
    
    // 设置网络端点
    void setNetworkEndpoint(const std::string& address, int port) {
        localEndpoint = address + ":" + std::to_string(port);
    }
    
    // 设置串口端点
    void setSerialEndpoint(const std::string& device) {
        localEndpoint = device;
    }
    
    // 网络端口特有参数
    std::string getMulticastGroup() const { return getExtParam("multicast_group"); }
    int getTTL() const { return std::stoi(getExtParam("ttl", "64")); }
    bool isLoopback() const { return getExtParam("loopback", "false") == "true"; }
    int getMaxConnections() const { return std::stoi(getExtParam("max_connections", "10")); }
    int getTimeout() const { return std::stoi(getExtParam("timeout", "30")); }
    
    // 串口特有参数
    int getBaudRate() const { return std::stoi(getExtParam("baud_rate", "9600")); }
    int getDataBits() const { return std::stoi(getExtParam("data_bits", "8")); }
    int getStopBits() const { return std::stoi(getExtParam("stop_bits", "1")); }
    std::string getParity() const { return getExtParam("parity", "none"); }
    std::string getFlowControl() const { return getExtParam("flow_control", "none"); }
};

// 类型转换工具函数

/**
 * 端口类型到字符串的转换
 * @param type 端口类型
 * @return 类型字符串
 */
std::string typeToString(EndPointType type);

/**
 * 字符串到端口类型的转换
 * @param typeStr 类型字符串
 * @return 端口类型
 */
EndPointType stringToType(const std::string& typeStr);

} // namespace EndPoint
} // namespace UMPD