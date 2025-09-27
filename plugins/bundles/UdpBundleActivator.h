#pragma once

#include "EndPoint/IEndPoint.h"
#include "Poco/OSP/BundleActivator.h"
#include "Poco/OSP/BundleContext.h"
#include "Poco/OSP/ServiceRef.h"
#include <vector>

namespace UMPD {
namespace EndPoint {
namespace Bundles {
namespace UDP {

/**
 * UDP Bundle 激活器
 * 负责注册和注销UDP端口服务
 * 注册两种UDP服务：UDP_UNICAST 和 UDP_MULTICAST
 */
class UdpBundleActivator : public Poco::OSP::BundleActivator {
public:
    UdpBundleActivator();
    virtual ~UdpBundleActivator() = default;
    
    void start(Poco::OSP::BundleContext::Ptr context) override;
    void stop(Poco::OSP::BundleContext::Ptr context) override;

private:
    std::vector<Poco::OSP::ServiceRef::Ptr> serviceRefs_;
};

} // namespace UDP
} // namespace Bundles
} // namespace EndPoint
} // namespace UMPD