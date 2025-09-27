cmake_minimum_required(VERSION 3.16)

project(UMPD_EndPoint 
    VERSION 1.0.0 
    DESCRIPTION "UMPD Communication EndPoint Library"
    LANGUAGES CXX)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置构建类型
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# 编译选项
if(MSVC)
    add_compile_options(/W4)
    add_compile_definitions(_WIN32_WINNT=0x0601) # Windows 7+
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# 查找依赖
find_package(Poco REQUIRED COMPONENTS Net Foundation OSP)

# 头文件目录
set(INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)
set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(PLUGINS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/plugins)

# 收集源文件
file(GLOB_RECURSE CORE_SOURCES 
    "${SRC_DIR}/*.cpp"
    "${SRC_DIR}/*.h"
)

file(GLOB_RECURSE TCP_SOURCES 
    "${PLUGINS_DIR}/TCP/*.cpp"
    "${PLUGINS_DIR}/TCP/*.h"
)

file(GLOB_RECURSE UDP_SOURCES 
    "${PLUGINS_DIR}/UDP/*.cpp"
    "${PLUGINS_DIR}/UDP/*.h"
)

file(GLOB_RECURSE BUNDLE_SOURCES 
    "${PLUGINS_DIR}/bundles/*.cpp"
    "${PLUGINS_DIR}/bundles/*.h"
)

file(GLOB_RECURSE HEADER_FILES 
    "${INCLUDE_DIR}/*.h"
)

# 创建核心库
add_library(UMPDEndPoint STATIC
    ${CORE_SOURCES}
    ${TCP_SOURCES}
    ${UDP_SOURCES}
    ${BUNDLE_SOURCES}
    ${HEADER_FILES}
)

# 设置包含目录
target_include_directories(UMPDEndPoint
    PUBLIC 
        $<BUILD_INTERFACE:${INCLUDE_DIR}>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${SRC_DIR}
        ${PLUGINS_DIR}
)

# 链接依赖库
target_link_libraries(UMPDEndPoint
    PUBLIC
        Poco::Net
        Poco::Foundation
        Poco::OSP
)

# Windows特定链接库
if(WIN32)
    target_link_libraries(UMPDEndPoint
        PRIVATE
            ws2_32
            wsock32
    )
endif()

# 设置库属性
set_target_properties(UMPDEndPoint PROPERTIES
    OUTPUT_NAME "umpd_endpoint"
    DEBUG_POSTFIX "d"
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    PUBLIC_HEADER "${INCLUDE_DIR}/EndPoint/EndPoint.h"
)

# 创建示例程序选项
option(BUILD_EXAMPLES "Build example programs" ON)
if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# 创建测试程序选项
option(BUILD_TESTS "Build test programs" ON)
if(BUILD_TESTS)
    add_subdirectory(test)
endif()

# 安装配置
include(GNUInstallDirs)

# 安装库文件
install(TARGETS UMPDEndPoint
    EXPORT UMPDEndPointTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/EndPoint
)

# 安装头文件
install(DIRECTORY ${INCLUDE_DIR}/EndPoint
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    FILES_MATCHING PATTERN "*.h"
)

# 导出配置
install(EXPORT UMPDEndPointTargets
    FILE UMPDEndPointTargets.cmake
    NAMESPACE UMPD::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/UMPDEndPoint
)

# 创建配置文件
include(CMakePackageConfigHelpers)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/Config.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/UMPDEndPointConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/UMPDEndPoint
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/UMPDEndPointConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/UMPDEndPointConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/UMPDEndPointConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/UMPDEndPoint
)

# 显示配置信息
message(STATUS "UMPD EndPoint Library Configuration:")
message(STATUS "  Version: ${PROJECT_VERSION}")
message(STATUS "  Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  Build Examples: ${BUILD_EXAMPLES}")
message(STATUS "  Build Tests: ${BUILD_TESTS}")
message(STATUS "  Install Prefix: ${CMAKE_INSTALL_PREFIX}")