#include "EndPoint/BaseEndPoint.h"
#include <stdexcept>

namespace UMPD {
namespace EndPoint {

BaseEndPoint::BaseEndPoint() 
    : state_(EndPointState::CLOSED)
    , eventHandler_(nullptr)
    , sentBytes_(0)
    , receivedBytes_(0)
    , sentPackets_(0)
    , receivedPackets_(0) {
}

BaseEndPoint::~BaseEndPoint() {
    // 确保端口关闭
    if (state_ != EndPointState::CLOSED) {
        close();
    }
}

void BaseEndPoint::setEventHandler(INetworkEventHandler* handler) {
    std::lock_guard<std::mutex> lock(handlerMutex_);
    eventHandler_ = handler;
}

EndPointState BaseEndPoint::getState() const {
    return state_.load();
}

uint16_t BaseEndPoint::getEndPointId() const {
    std::lock_guard<std::mutex> lock(configMutex_);
    return config_.endPointId;
}

EndPointType BaseEndPoint::getEndPointType() const {
    std::lock_guard<std::mutex> lock(configMutex_);
    return config_.endPointType;
}

EndPointConfig BaseEndPoint::getConfig() const {
    return getConfigSafe();
}

bool BaseEndPoint::setExtensionParam(const std::string& key, const std::string& value, bool applyImmediately) {
    std::string oldValue;
    
    {
        std::lock_guard<std::mutex> lock(configMutex_);
        oldValue = config_.getExtParam(key);
        config_.setExtParam(key, value);
    }
    
    // 通知子类参数发生变更
    bool success = onExtensionParamChanged(key, oldValue, value);
    
    // 如果要求立即应用，则调用应用变更
    if (success && applyImmediately) {
        success = applyExtensionChanges();
    }
    
    return success;
}

std::string BaseEndPoint::getExtensionParam(const std::string& key, const std::string& defaultValue) const {
    std::lock_guard<std::mutex> lock(configMutex_);
    return config_.getExtParam(key, defaultValue);
}

bool BaseEndPoint::setExtensionParams(const std::map<std::string, std::string>& params, bool applyImmediately) {
    std::map<std::string, std::string> oldParams;
    
    {
        std::lock_guard<std::mutex> lock(configMutex_);
        oldParams = config_.extensionParams;
        
        for (const auto& pair : params) {
            config_.setExtParam(pair.first, pair.second);
        }
    }
    
    // 批量通知参数变更
    bool success = true;
    for (const auto& pair : params) {
        std::string oldValue;
        auto it = oldParams.find(pair.first);
        if (it != oldParams.end()) {
            oldValue = it->second;
        }
        
        if (!onExtensionParamChanged(pair.first, oldValue, pair.second)) {
            success = false;
        }
    }
    
    // 如果要求立即应用，则调用应用变更
    if (success && applyImmediately) {
        success = applyExtensionChanges();
    }
    
    return success;
}

std::map<std::string, std::string> BaseEndPoint::getExtensionParams() const {
    std::lock_guard<std::mutex> lock(configMutex_);
    return config_.extensionParams;
}

bool BaseEndPoint::applyExtensionChanges() {
    return onApplyExtensionChanges();
}

size_t BaseEndPoint::getSentBytes() const {
    return sentBytes_.load();
}

size_t BaseEndPoint::getReceivedBytes() const {
    return receivedBytes_.load();
}

size_t BaseEndPoint::getSentPackets() const {
    return sentPackets_.load();
}

size_t BaseEndPoint::getReceivedPackets() const {
    return receivedPackets_.load();
}

void BaseEndPoint::notifyEvent(const NetworkEvent& event) {
    std::lock_guard<std::mutex> lock(handlerMutex_);
    if (eventHandler_) {
        try {
            eventHandler_->onNetworkEvent(event);
        } catch (const std::exception& e) {
            // 记录异常但不传播，避免回调异常影响端口正常工作
            // 可以考虑添加日志记录
        }
    }
}

void BaseEndPoint::updateSentStats(size_t bytes) {
    sentBytes_.fetch_add(bytes);
    sentPackets_.fetch_add(1);
}

void BaseEndPoint::updateReceivedStats(size_t bytes) {
    receivedBytes_.fetch_add(bytes);
    receivedPackets_.fetch_add(1);
}

void BaseEndPoint::setState(EndPointState state) {
    state_.store(state);
}

EndPointConfig BaseEndPoint::getConfigSafe() const {
    std::lock_guard<std::mutex> lock(configMutex_);
    return config_;
}

bool BaseEndPoint::onExtensionParamChanged(const std::string& key, 
                                          const std::string& oldValue, 
                                          const std::string& newValue) {
    // 默认实现：仅记录参数变更，不做特殊处理
    // 子类可以重写此方法来实现特定的参数处理逻辑
    return true;
}

bool BaseEndPoint::onApplyExtensionChanges() {
    // 默认实现：不需要特殊处理
    // 子类可以重写此方法来实现参数应用逻辑
    return true;
}

} // namespace EndPoint
} // namespace UMPD