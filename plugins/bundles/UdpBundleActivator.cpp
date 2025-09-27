#include "UdpBundleActivator.h"
#include "../UDP/UdpEndPoint.h"
#include "Poco/ClassLibrary.h"

namespace UMPD {
namespace EndPoint {
namespace Bundles {
namespace UDP {

UdpBundleActivator::UdpBundleActivator() {
}

void UdpBundleActivator::start(Poco::OSP::BundleContext::Ptr context) {
    // 注册UDP_UNICAST服务
    IEndPointPtr udpUnicastService = new UdpUnicastEndPoint();
    Poco::OSP::Properties unicastProps;
    unicastProps.set("endpoint.type", "UDP_UNICAST");
    
    auto unicastRef = context->registry().registerService(
        "UDP_UNICAST",           // 服务名称
        udpUnicastService,       // 服务实例
        unicastProps            // 服务属性
    );
    serviceRefs_.push_back(unicastRef);
    
    // 注册UDP_MULTICAST服务
    IEndPointPtr udpMulticastService = new UdpMulticastEndPoint();
    Poco::OSP::Properties multicastProps;
    multicastProps.set("endpoint.type", "UDP_MULTICAST");
    
    auto multicastRef = context->registry().registerService(
        "UDP_MULTICAST",        // 服务名称
        udpMulticastService,     // 服务实例
        multicastProps          // 服务属性
    );
    serviceRefs_.push_back(multicastRef);
}

void UdpBundleActivator::stop(Poco::OSP::BundleContext::Ptr context) {
    // 注销所有服务
    for (auto& serviceRef : serviceRefs_) {
        if (serviceRef) {
            context->registry().unregisterService(serviceRef);
        }
    }
    serviceRefs_.clear();
}

} // namespace UDP
} // namespace Bundles
} // namespace EndPoint
} // namespace UMPD

// 导出Bundle激活器
POCO_BEGIN_MANIFEST(Poco::OSP::BundleActivator)
    POCO_EXPORT_CLASS(UMPD::EndPoint::Bundles::UDP::UdpBundleActivator)
POCO_END_MANIFEST