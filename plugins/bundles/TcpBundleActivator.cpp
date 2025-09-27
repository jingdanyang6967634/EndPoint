#include "TcpBundleActivator.h"
#include "../TCP/TcpEndPoint.h"
#include "Poco/ClassLibrary.h"

namespace UMPD {
namespace EndPoint {
namespace Bundles {
namespace TCP {

TcpBundleActivator::TcpBundleActivator() {
}

void TcpBundleActivator::start(Poco::OSP::BundleContext::Ptr context) {
    // 注册TCP_SERVER服务
    IEndPointPtr tcpServerService = new TcpServerEndPoint();
    Poco::OSP::Properties serverProps;
    serverProps.set("endpoint.type", "TCP_SERVER");
    
    auto serverRef = context->registry().registerService(
        "TCP_SERVER",           // 服务名称
        tcpServerService,       // 服务实例
        serverProps            // 服务属性
    );
    serviceRefs_.push_back(serverRef);
    
    // 注册TCP_CLIENT服务
    IEndPointPtr tcpClientService = new TcpClientEndPoint();
    Poco::OSP::Properties clientProps;
    clientProps.set("endpoint.type", "TCP_CLIENT");
    
    auto clientRef = context->registry().registerService(
        "TCP_CLIENT",           // 服务名称
        tcpClientService,       // 服务实例
        clientProps            // 服务属性
    );
    serviceRefs_.push_back(clientRef);
}

void TcpBundleActivator::stop(Poco::OSP::BundleContext::Ptr context) {
    // 注销所有服务
    for (auto& serviceRef : serviceRefs_) {
        if (serviceRef) {
            context->registry().unregisterService(serviceRef);
        }
    }
    serviceRefs_.clear();
}

} // namespace TCP
} // namespace Bundles
} // namespace EndPoint
} // namespace UMPD

// 导出Bundle激活器
POCO_BEGIN_MANIFEST(Poco::OSP::BundleActivator)
    POCO_EXPORT_CLASS(UMPD::EndPoint::Bundles::TCP::TcpBundleActivator)
POCO_END_MANIFEST