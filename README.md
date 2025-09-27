# UMPD EndPoint 通信端口库

UMPD EndPoint 是一个统一的通信端口抽象库，基于 Poco Net 框架实现，支持 TCP、UDP 等多种通信方式。采用 OSP (Open Service Platform) 服务架构，提供插件化的通信端口服务。

## 特性

- **统一抽象接口**: 所有通信方式都实现相同的 IEndPoint 接口
- **多协议支持**: TCP Server/Client, UDP Unicast/Multicast
- **OSP服务架构**: 基于 Poco OSP 的服务注册和发现机制
- **插件化Bundle**: 每种通信类型作为独立的 OSP Bundle
- **线程安全**: 所有操作都是线程安全的
- **事件驱动**: 基于事件的异步通信模型
- **统计功能**: 内置通信统计信息收集
- **动态配置**: 支持运行时动态调整扩展参数
- **跨平台**: 支持 Windows 和 Linux

## 系统要求

- C++17 或更高版本
- CMake 3.16 或更高版本
- Poco C++ Libraries (Net, Foundation, OSP)

### Windows
- Visual Studio 2019 或更高版本
- 或者 MinGW-w64

### Linux
- GCC 7 或更高版本
- 或者 Clang 7 或更高版本

## 构建说明

### 1. 安装依赖

#### Windows (vcpkg)
```powershell
vcpkg install poco[net,osp]
```

#### Ubuntu/Debian
```bash
sudo apt-get install libpoco-dev
```

#### CentOS/RHEL
```bash
sudo yum install poco-devel
```

### 2. 构建库

```bash
# 创建构建目录
mkdir build
cd build

# 配置CMake
cmake ..

# 构建
cmake --build . --config Release

# 运行测试
ctest
```

### 3. 安装（可选）

```bash
cmake --install . --prefix /usr/local
```

## 使用示例

### OSP服务使用（推荐）

```cpp
#include "EndPoint/IEndPoint.h"
#include "Poco/OSP/BundleContext.h"
#include "Poco/OSP/ServiceRegistry.h"

using namespace UMPD::EndPoint;
using namespace Poco::OSP;

// 1. 获取OSP服务
ServiceRegistry& registry = context->registry();
ServiceRef::Ptr serviceRef = registry.findByName("UDP_MULTICAST");
IEndPointPtr endpoint = serviceRef->castedInstance<IEndPoint>();

// 2. 配置端口
EndPointConfig config;
config.endPointId = 1;
config.endPointType = EndPointType::UDP_MULTICAST;
config.setNetworkEndpoint("192.168.1.10", 7591);
config.setExtParam("multicast_group", "239.1.1.1");

// 3. 设置事件处理器
endpoint->setEventHandler(&myHandler);

// 4. 初始化并开启
endpoint->initialize(config);
endpoint->open();

// 5. 发送数据
std::vector<uint8_t> data = {0x01, 0x02, 0x03};
endpoint->send(data);

// 6. 清理
endpoint->close();
```

### 直接实例化使用

```cpp
#include "EndPoint/IEndPoint.h"
#include "plugins/UDP/UdpEndPoint.h"

using namespace UMPD::EndPoint;

// 1. 直接创建端口实例
auto endpoint = std::make_unique<UDP::UdpMulticastEndPoint>();

// 2. 配置端口
EndPointConfig config;
config.endPointId = 1;
config.endPointType = EndPointType::UDP_MULTICAST;
config.setNetworkEndpoint("192.168.1.10", 7591);
config.setExtParam("multicast_group", "239.1.1.1");

// 3. 设置事件处理器
endpoint->setEventHandler(&myHandler);

// 4. 初始化并开启
endpoint->initialize(config);
endpoint->open();

// 5. 发送数据
std::vector<uint8_t> data = {0x01, 0x02, 0x03};
endpoint->send(data);

// 6. 清理
endpoint->close();
```

### UDP 组播示例

#### 通过OSP服务获取
```cpp
// 获取UDP组播服务
ServiceRef::Ptr serviceRef = registry.findByName("UDP_MULTICAST");
IEndPointPtr endpoint = serviceRef->castedInstance<IEndPoint>();

EndPointConfig config;
config.endPointId = 1;
config.endPointType = EndPointType::UDP_MULTICAST;
config.setNetworkEndpoint("192.168.1.10", 7591);
config.setExtParam("multicast_group", "239.1.1.1");
config.setExtParam("ttl", "32");
config.setExtParam("loopback", "false");

endpoint->initialize(config);
endpoint->open();

// 发送数据到组播组
std::vector<uint8_t> data = {'H', 'e', 'l', 'l', 'o'};
endpoint->send(data);
```

#### 直接实例化
```cpp
// 直接创建UDP组播端口
auto endpoint = std::make_unique<UDP::UdpMulticastEndPoint>();

EndPointConfig config;
config.endPointId = 1;
config.endPointType = EndPointType::UDP_MULTICAST;
config.setNetworkEndpoint("192.168.1.10", 7591);
config.setExtParam("multicast_group", "239.1.1.1");
config.setExtParam("ttl", "32");
config.setExtParam("loopback", "false");

endpoint->initialize(config);
endpoint->open();

// 发送数据到组播组
std::vector<uint8_t> data = {'H', 'e', 'l', 'l', 'o'};
endpoint->send(data);
```

### TCP 服务端示例

#### 通过OSP服务获取
```cpp
// 获取TCP服务器服务
ServiceRef::Ptr serviceRef = registry.findByName("TCP_SERVER");
IEndPointPtr endpoint = serviceRef->castedInstance<IEndPoint>();

EndPointConfig config;
config.endPointId = 1;
config.endPointType = EndPointType::TCP_SERVER;
config.setNetworkEndpoint("127.0.0.1", 9598);
config.setExtParam("max_connections", "10");

endpoint->initialize(config);
endpoint->open();

// 广播消息到所有客户端
std::vector<uint8_t> data = {'B', 'r', 'o', 'a', 'd', 'c', 'a', 's', 't'};
endpoint->send(data);  // 空target表示广播

// 发送消息到特定客户端
endpoint->send(data, "192.168.1.100:12345");
```

#### 直接实例化
```cpp
// 直接创建TCP服务端
auto endpoint = std::make_unique<TCP::TcpServerEndPoint>();

EndPointConfig config;
config.endPointId = 1;
config.endPointType = EndPointType::TCP_SERVER;
config.setNetworkEndpoint("127.0.0.1", 9598);
config.setExtParam("max_connections", "10");

endpoint->initialize(config);
endpoint->open();

// 广播消息到所有客户端
std::vector<uint8_t> data = {'B', 'r', 'o', 'a', 'd', 'c', 'a', 's', 't'};
endpoint->send(data);  // 空target表示广播

// 发送消息到特定客户端
endpoint->send(data, "192.168.1.100:12345");
```

### 扩展参数动态配置

```cpp
// 获取当前组播地址
std::string currentGroup = endpoint->getExtensionParam("multicast_group");
std::cout << "当前组播地址: " << currentGroup << std::endl;

// 方式1：分离设置和应用（适合批量操作）
if (endpoint->setExtensionParam("multicast_group", "239.1.1.2")) {
    if (endpoint->applyExtensionChanges()) {
        std::cout << "组播地址更改成功!" << std::endl;
    }
}

// 方式2：立即应用（适合单个参数调整）
if (endpoint->setExtensionParam("multicast_group", "239.1.1.2", true)) {
    std::cout << "组播地址立即更改成功!" << std::endl;
}

// 批量设置参数
std::map<std::string, std::string> newParams = {
    {"multicast_group", "239.1.1.3"},
    {"ttl", "64"},
    {"loopback", "false"}
};

// 方式1：批量设置后应用
if (endpoint->setExtensionParams(newParams)) {
    endpoint->applyExtensionChanges();
    std::cout << "批量参数更改成功!" << std::endl;
}

// 方式2：批量立即应用
if (endpoint->setExtensionParams(newParams, true)) {
    std::cout << "批量参数立即更改成功!" << std::endl;
}

// 获取所有扩展参数
auto allParams = endpoint->getExtensionParams();
for (const auto& pair : allParams) {
    std::cout << pair.first << " = " << pair.second << std::endl;
}
```

### TCP 客户端示例

#### 通过OSP服务获取
```cpp
// 获取TCP客户端服务
ServiceRef::Ptr serviceRef = registry.findByName("TCP_CLIENT");
IEndPointPtr endpoint = serviceRef->castedInstance<IEndPoint>();

EndPointConfig config;
config.endPointId = 2;
config.endPointType = EndPointType::TCP_CLIENT;
config.setNetworkEndpoint("0.0.0.0", 0);  // 客户端本地地址
config.setExtParam("remote_endpoint", "127.0.0.1:9598");  // 服务器地址

endpoint->initialize(config);
endpoint->open();

// 发送数据到服务器
std::vector<uint8_t> data = {'H', 'e', 'l', 'l', 'o'};
endpoint->send(data);
```

#### 直接实例化
```cpp
// 直接创建TCP客户端
auto endpoint = std::make_unique<TCP::TcpClientEndPoint>();

EndPointConfig config;
config.endPointId = 2;
config.endPointType = EndPointType::TCP_CLIENT;
config.setNetworkEndpoint("0.0.0.0", 0);  // 客户端本地地址
config.setExtParam("remote_endpoint", "127.0.0.1:9598");  // 服务器地址

endpoint->initialize(config);
endpoint->open();

// 发送数据到服务器
std::vector<uint8_t> data = {'H', 'e', 'l', 'l', 'o'};
endpoint->send(data);
```

## 事件处理

```cpp
class MyEventHandler : public INetworkEventHandler {
public:
    void onNetworkEvent(const NetworkEvent& event) override {
        switch (event.type) {
            case NetworkEventType::DATA_RECEIVED:
                std::cout << "收到数据来自: " << event.sourceInfo << std::endl;
                // 处理 event.payload
                break;
                
            case NetworkEventType::ERROR_OCCURRED:
                std::cout << "错误: " << event.getErrorMessage() << std::endl;
                break;
        }
    }
};
```

## 配置参数

### 通用参数

- `timeout`: 超时时间（秒）
- `max_connections`: 最大连接数（TCP Server用）

### UDP 特有参数

- `multicast_group`: 组播地址（UDP Multicast用）
- `ttl`: TTL值（UDP Multicast用）
- `loopback`: 是否允许回环（UDP Multicast用）

### TCP Client 特有参数

- `remote_endpoint`: 远程服务器地址（格式：IP:Port）

## OSP Bundle 服务架构

### 可用的服务

- **UDP_UNICAST** - UDP单播通信服务
- **UDP_MULTICAST** - UDP组播通信服务
- **TCP_SERVER** - TCP服务器通信服务
- **TCP_CLIENT** - TCP客户端通信服务

### 服务获取示例

```cpp
// 获取所有可用的端口服务
std::vector<std::string> serviceNames = {
    "UDP_UNICAST", "UDP_MULTICAST", "TCP_SERVER", "TCP_CLIENT"
};

ServiceRegistry& registry = context->registry();

for (const auto& serviceName : serviceNames) {
    ServiceRef::Ptr serviceRef = registry.findByName(serviceName);
    if (serviceRef) {
        IEndPointPtr endpoint = serviceRef->castedInstance<IEndPoint>();
        std::cout << "服务 " << serviceName << " 可用" << std::endl;
        
        // 显示服务属性
        const Properties& props = serviceRef->properties();
        std::string endpointType = props.get("endpoint.type", "unknown");
        std::cout << "  类型: " << endpointType << std::endl;
    }
}
```

## 扩展新的端口类型

### 1. 实现端口类

```cpp
class MyCustomEndPoint : public BaseEndPoint {
public:
    // 实现必要的虚函数
    bool initialize(const EndPointConfig& config) override {
        // 初始化实现
        return true;
    }
    
    bool open() override {
        // 开启实现
        return true;
    }
    
    bool close() override {
        // 关闭实现
        return true;
    }
    
    bool send(const std::vector<uint8_t>& data, const std::string& target = "") override {
        // 发送实现
        return true;
    }
};
```

### 2. 创建 Bundle 激活器

```cpp
class CustomBundleActivator : public Poco::OSP::BundleActivator {
public:
    void start(Poco::OSP::BundleContext::Ptr context) override {
        // 注册新的服务
        IEndPointPtr customService = new MyCustomEndPoint();
        Poco::OSP::Properties props;
        props.set("endpoint.type", "MY_CUSTOM");
        
        auto serviceRef = context->registry().registerService(
            "MY_CUSTOM",        // 服务名称
            customService,      // 服务实例
            props              // 服务属性
        );
        serviceRefs_.push_back(serviceRef);
    }
    
    void stop(Poco::OSP::BundleContext::Ptr context) override {
        // 注销服务
        for (auto& serviceRef : serviceRefs_) {
            context->registry().unregisterService(serviceRef);
        }
        serviceRefs_.clear();
    }
    
private:
    std::vector<Poco::OSP::ServiceRef::Ptr> serviceRefs_;
};

// 导出Bundle激活器
POCO_BEGIN_MANIFEST(Poco::OSP::BundleActivator)
    POCO_EXPORT_CLASS(CustomBundleActivator)
POCO_END_MANIFEST
```

### 3. 创建 Bundle 属性文件

```properties
# custom-bundle.properties
Manifest-Version: 1.0
Bundle-Name: Custom EndPoint Bundle
Bundle-SymbolicName: com.example.endpoint.custom
Bundle-Version: 1.0.0
Bundle-Activator: CustomBundleActivator
Require-Bundle: com.umpd.endpoint.core
Provide-Service: MY_CUSTOM
Bundle-Library: CustomBundle
```

## 错误处理

所有操作都会返回布尔值表示成功或失败。详细的错误信息通过事件处理器的 `ERROR_OCCURRED` 事件提供。

## 线程安全

- 所有公共接口都是线程安全的
- 事件回调在独立线程中执行
- 统计信息使用原子操作更新

## 性能考虑

- 使用对象池减少内存分配
- 异步I/O避免阻塞
- 最小化数据拷贝

## 许可证

本项目采用 [许可证名称] 许可证。详见 LICENSE 文件。

## 贡献

欢迎提交 Issue 和 Pull Request！

## 更新日志

### v2.0.0 (当前版本)
- **架构重构**: 采用OSP服务架构，移除EndPointFactory
- **Bundle化**: 每种通信类型作为独立的OSP Bundle
- **服务注册**: UDP_UNICAST, UDP_MULTICAST, TCP_SERVER, TCP_CLIENT作为独立服务
- **灵活扩展参数**: 支持立即应用和批量应用两种模式
- **简化架构**: 移除不必要的中间层，提高可维护性
- **新示例**: 提供直接实例化和OSP服务两种使用方式的示例

### v1.0.0
- 初始版本
- 支持 TCP Server/Client
- 支持 UDP Unicast/Multicast
- 工厂模式和插件机制
- 完整的示例和测试