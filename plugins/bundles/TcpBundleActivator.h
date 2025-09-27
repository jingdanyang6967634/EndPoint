#pragma once

#include "EndPoint/IEndPoint.h"
#include "Poco/OSP/BundleActivator.h"
#include "Poco/OSP/BundleContext.h"
#include "Poco/OSP/ServiceRef.h"
#include <vector>

namespace UMPD {
namespace EndPoint {
namespace Bundles {
namespace TCP {

/**
 * TCP Bundle 激活器
 * 负责注册和注销TCP端口服务
 * 注册两种TCP服务：TCP_SERVER 和 TCP_CLIENT
 */
class TcpBundleActivator : public Poco::OSP::BundleActivator {
public:
    TcpBundleActivator();
    virtual ~TcpBundleActivator() = default;
    
    void start(Poco::OSP::BundleContext::Ptr context) override;
    void stop(Poco::OSP::BundleContext::Ptr context) override;

private:
    std::vector<Poco::OSP::ServiceRef::Ptr> serviceRefs_;
};

} // namespace TCP
} // namespace Bundles
} // namespace EndPoint
} // namespace UMPD