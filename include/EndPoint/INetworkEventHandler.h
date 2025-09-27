#pragma once

#include "EndPointTypes.h"

namespace UMPD {
namespace EndPoint {

// 网络事件处理器接口
class INetworkEventHandler {
public:
    virtual ~INetworkEventHandler() = default;
    
    /**
     * 处理网络事件
     * @param event 网络事件
     */
    virtual void onNetworkEvent(const NetworkEvent& event) = 0;
};

} // namespace EndPoint
} // namespace UMPD