#pragma once

#include "IEndPoint.h"
#include <mutex>
#include <atomic>

namespace UMPD {
namespace EndPoint {

// 基础端口实现 - 提供通用功能
class BaseEndPoint : public IEndPoint {
public:
    BaseEndPoint();
    virtual ~BaseEndPoint();
    
    // 通用实现
    void setEventHandler(INetworkEventHandler* handler) override;
    EndPointState getState() const override;
    uint16_t getEndPointId() const override;
    EndPointType getEndPointType() const override;
    EndPointConfig getConfig() const override;
    
    // 扩展参数管理实现
    bool setExtensionParam(const std::string& key, const std::string& value, bool applyImmediately = false) override;
    std::string getExtensionParam(const std::string& key, const std::string& defaultValue = "") const override;
    bool setExtensionParams(const std::map<std::string, std::string>& params, bool applyImmediately = false) override;
    std::map<std::string, std::string> getExtensionParams() const override;
    bool applyExtensionChanges() override;
    
    size_t getSentBytes() const override;
    size_t getReceivedBytes() const override;
    size_t getSentPackets() const override;
    size_t getReceivedPackets() const override;
    
protected:
    // 通用工具方法
    
    /**
     * 通知事件
     * @param event 网络事件
     */
    void notifyEvent(const NetworkEvent& event);
    
    /**
     * 更新发送统计
     * @param bytes 发送字节数
     */
    void updateSentStats(size_t bytes);
    
    /**
     * 更新接收统计
     * @param bytes 接收字节数
     */
    void updateReceivedStats(size_t bytes);
    
    /**
     * 设置端口状态
     * @param state 新状态
     */
    void setState(EndPointState state);
    
    /**
     * 获取线程安全的配置副本
     * @return 配置副本
     */
    EndPointConfig getConfigSafe() const;
    
    /**
     * 处理扩展参数变更（子类可重写以实现特定逻辑）
     * @param key 参数键
     * @param oldValue 旧值
     * @param newValue 新值
     * @return 成功返回true，失败返回false
     */
    virtual bool onExtensionParamChanged(const std::string& key, 
                                        const std::string& oldValue, 
                                        const std::string& newValue);
    
    /**
     * 应用扩展参数变更的实际处理（子类可重写）
     * @return 成功返回true，失败返回false
     */
    virtual bool onApplyExtensionChanges();
    
protected:
    EndPointConfig config_;                        // 端口配置
    std::atomic<EndPointState> state_;            // 端口状态（原子操作）
    INetworkEventHandler* eventHandler_;         // 事件处理器
    
    // 统计信息（原子操作保证线程安全）
    std::atomic<size_t> sentBytes_;
    std::atomic<size_t> receivedBytes_;
    std::atomic<size_t> sentPackets_;
    std::atomic<size_t> receivedPackets_;
    
    // 线程安全保护
    mutable std::mutex configMutex_;             // 配置访问保护
    mutable std::mutex handlerMutex_;            // 事件处理器访问保护
};

} // namespace EndPoint
} // namespace UMPD