#pragma once

#include "EndPointTypes.h"
#include "INetworkEventHandler.h"
#include "Poco/OSP/Service.h"
#include "Poco/AutoPtr.h"

namespace UMPD {
namespace EndPoint {

// 统一抽象通信端口接口 - 按照通信连接架构设计规范
// 作为OSP服务接口，可以被OSP服务注册表管理
class IEndPoint : public Poco::OSP::Service {
public:
    virtual ~IEndPoint() = default;
    
    /**
     * 端口生命周期管理
     */
    
    /**
     * 初始化端口
     * @param config 端口配置
     * @return 成功返回true，失败返回false
     */
    virtual bool initialize(const EndPointConfig& config) = 0;
    
    /**
     * 开启端口
     * @return 成功返回true，失败返回false
     */
    virtual bool open() = 0;
    
    /**
     * 关闭端口
     * @return 成功返回true，失败返回false
     */
    virtual bool close() = 0;
    
    /**
     * 数据发送 - 根据端口类型不同参数含义不同
     * @param data 要发送的数据
     * @param target 目标地址（格式依据端口类型而定）
     * @return 成功返回true，失败返回false
     */
    virtual bool send(const std::vector<uint8_t>& data, 
                     const std::string& target = "") = 0;
    
    /**
     * 处理器设置
     */
    
    /**
     * 设置事件处理器
     * @param handler 事件处理器指针
     */
    virtual void setEventHandler(INetworkEventHandler* handler) = 0;
    
    /**
     * 端口状态管理
     */
    
    /**
     * 获取端口状态
     * @return 端口当前状态
     */
    virtual EndPointState getState() const = 0;
    
    /**
     * 获取端口ID
     * @return 端口ID
     */
    virtual uint16_t getEndPointId() const = 0;
    
    /**
     * 获取端口类型
     * @return 端口类型
     */
    virtual EndPointType getEndPointType() const = 0;
    
    /**
     * 配置管理
     */
    
    /**
     * 获取端口配置
     * @return 端口配置信息
     */
    virtual EndPointConfig getConfig() const = 0;
    
    /**
     * 设置扩展参数
     * @param key 参数键
     * @param value 参数值
     * @param applyImmediately 是否立即应用变更（默认false）
     * @return 成功返回true，失败返回false
     */
    virtual bool setExtensionParam(const std::string& key, const std::string& value, bool applyImmediately = false) = 0;
    
    /**
     * 获取扩展参数
     * @param key 参数键
     * @param defaultValue 默认值
     * @return 参数值
     */
    virtual std::string getExtensionParam(const std::string& key, const std::string& defaultValue = "") const = 0;
    
    /**
     * 批量设置扩展参数
     * @param params 参数映射
     * @param applyImmediately 是否立即应用变更（默认false）
     * @return 成功返回true，失败返回false
     */
    virtual bool setExtensionParams(const std::map<std::string, std::string>& params, bool applyImmediately = false) = 0;
    
    /**
     * 获取所有扩展参数
     * @return 参数映射
     */
    virtual std::map<std::string, std::string> getExtensionParams() const = 0;
    
    /**
     * 应用扩展参数更改（对于需要重新配置的参数）
     * @return 成功返回true，失败返回false
     */
    virtual bool applyExtensionChanges() = 0;
    
    /**
     * 统计信息
     */
    
    /**
     * 获取发送字节数
     * @return 发送字节数
     */
    virtual size_t getSentBytes() const = 0;
    
    /**
     * 获取接收字节数
     * @return 接收字节数
     */
    virtual size_t getReceivedBytes() const = 0;
    
    /**
     * 获取发送包数
     * @return 发送包数
     */
    virtual size_t getSentPackets() const = 0;
    
    /**
     * 获取接收包数
     * @return 接收包数
     */
    virtual size_t getReceivedPackets() const = 0;
};

// 便于使用的类型别名
typedef Poco::AutoPtr<IEndPoint> IEndPointPtr;

} // namespace EndPoint
} // namespace UMPD