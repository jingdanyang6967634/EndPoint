#pragma once

// 核心接口和类型
#include "EndPointTypes.h"
#include "INetworkEventHandler.h"
#include "IEndPoint.h"
#include "BaseEndPoint.h"

// 注意：原来的EndPointFactory已移除，现在推荐使用：
// 1. OSP服务模式：通过OSP服务注册表获取端口实例
// 2. 直接实例化：直接创建具体的端口实现类

/**
 * UMPD 通信端口库
 * 
 * 本库提供统一的通信端口抽象，支持TCP、UDP等多种通信方式。
 * 设计遵循单一职责原则，每个端口类只负责一种通信方式。
 * 
 * 主要特性：
 * - 统一的端口抽象接口
 * - 支持TCP Server/Client
 * - 支持UDP Unicast/Multicast  
 * - OSP服务架构支持模块化和插件化
 * - 线程安全的实现
 * - 基于Poco Net库
 * 
 * OSP服务模式使用示例：
 * 
 * ```cpp
 * // 通过OSP服务注册表获取端口服务
 * ServiceRef::Ptr serviceRef = registry.findByName("UDP_MULTICAST");
 * IEndPointPtr endpoint = serviceRef->castedInstance<IEndPoint>();
 * 
 * // 配置端口
 * UMPD::EndPoint::EndPointConfig config;
 * config.endPointId = 1;
 * config.endPointType = UMPD::EndPoint::EndPointType::UDP_MULTICAST;
 * config.setNetworkEndpoint("192.168.1.10", 7591);
 * config.setExtParam("multicast_group", "239.1.1.1");
 * 
 * // 设置事件处理器
 * endpoint->setEventHandler(&myHandler);
 * 
 * // 初始化并开启端口
 * endpoint->initialize(config);
 * endpoint->open();
 * 
 * // 发送数据
 * std::vector<uint8_t> data = {0x01, 0x02, 0x03};
 * endpoint->send(data);
 * ```
 * 
 * 直接实例化使用示例：
 * 
 * ```cpp
 * // 直接创建端口实例
 * auto endpoint = std::make_unique<UDP::UdpMulticastEndPoint>();
 * 
 * // 其余使用方式相同...
 * ```
 */

namespace UMPD {
namespace EndPoint {

/**
 * 库版本信息
 */
constexpr const char* VERSION = "1.0.0";
constexpr int VERSION_MAJOR = 1;
constexpr int VERSION_MINOR = 0;
constexpr int VERSION_PATCH = 0;

} // namespace EndPoint
} // namespace UMPD