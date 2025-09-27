#include "EndPoint/EndPointTypes.h"
#include <map>

namespace UMPD {
namespace EndPoint {

std::string typeToString(EndPointType type) {
    switch (type) {
        case EndPointType::TCP_SERVER: return "TCP_SERVER";
        case EndPointType::TCP_CLIENT: return "TCP_CLIENT";
        case EndPointType::UDP_UNICAST: return "UDP_UNICAST";
        case EndPointType::UDP_MULTICAST: return "UDP_MULTICAST";
        case EndPointType::SERIAL_PORT: return "SERIAL_PORT";
        case EndPointType::ZMQ_REQ: return "ZMQ_REQ";
        case EndPointType::ZMQ_REP: return "ZMQ_REP";
        case EndPointType::ZMQ_PUB: return "ZMQ_PUB";
        case EndPointType::ZMQ_SUB: return "ZMQ_SUB";
        case EndPointType::ZMQ_PUSH: return "ZMQ_PUSH";
        case EndPointType::ZMQ_PULL: return "ZMQ_PULL";
        case EndPointType::ZMQ_DEALER: return "ZMQ_DEALER";
        case EndPointType::ZMQ_ROUTER: return "ZMQ_ROUTER";
        default: return "UNKNOWN";
    }
}

EndPointType stringToType(const std::string& typeStr) {
    static std::map<std::string, EndPointType> typeMap = {
        {"TCP_SERVER", EndPointType::TCP_SERVER},
        {"TCP_CLIENT", EndPointType::TCP_CLIENT},
        {"UDP_UNICAST", EndPointType::UDP_UNICAST},
        {"UDP_MULTICAST", EndPointType::UDP_MULTICAST},
        {"SERIAL_PORT", EndPointType::SERIAL_PORT},
        {"ZMQ_REQ", EndPointType::ZMQ_REQ},
        {"ZMQ_REP", EndPointType::ZMQ_REP},
        {"ZMQ_PUB", EndPointType::ZMQ_PUB},
        {"ZMQ_SUB", EndPointType::ZMQ_SUB},
        {"ZMQ_PUSH", EndPointType::ZMQ_PUSH},
        {"ZMQ_PULL", EndPointType::ZMQ_PULL},
        {"ZMQ_DEALER", EndPointType::ZMQ_DEALER},
        {"ZMQ_ROUTER", EndPointType::ZMQ_ROUTER}
    };
    
    auto it = typeMap.find(typeStr);
    return (it != typeMap.end()) ? it->second : EndPointType::TCP_SERVER;
}

} // namespace EndPoint
} // namespace UMPD