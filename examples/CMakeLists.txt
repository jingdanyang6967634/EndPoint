# 示例程序CMake配置

# 简化UDP组播示例
add_executable(simple_udp_multicast_example
    simple_udp_multicast_example.cpp
)

target_link_libraries(simple_udp_multicast_example
    PRIVATE UMPDEndPoint
)

# 简化TCP服务器示例
add_executable(simple_tcp_server_example
    simple_tcp_server_example.cpp
)

target_link_libraries(simple_tcp_server_example
    PRIVATE UMPDEndPoint
)

# OSP服务使用示例
add_executable(service_usage_example
    service_usage_example.cpp
)

target_link_libraries(service_usage_example
    PRIVATE UMPDEndPoint
)

# 设置示例程序属性
set_target_properties(
    simple_udp_multicast_example
    simple_tcp_server_example
    service_usage_example
    PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/examples
)

# 安装示例程序（可选）
option(INSTALL_EXAMPLES "Install example programs" OFF)
if(INSTALL_EXAMPLES)
    install(TARGETS 
        simple_udp_multicast_example
        simple_tcp_server_example
        service_usage_example
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}/examples
    )
endif()