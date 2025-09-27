# 测试程序CMake配置

# 查找测试框架（可选）
find_package(GTest QUIET)

if(GTest_FOUND)
    # 使用Google Test
    add_executable(endpoint_test
        endpoint_test.cpp
    )
    
    target_link_libraries(endpoint_test
        PRIVATE 
            UMPDEndPoint
            GTest::gtest_main
    )
    
    # 添加测试
    include(GoogleTest)
    gtest_discover_tests(endpoint_test)
    
else()
    # 简单的功能测试
    add_executable(simple_test
        simple_test.cpp
    )
    
    target_link_libraries(simple_test
        PRIVATE UMPDEndPoint
    )
endif()

# 设置测试程序属性
if(TARGET endpoint_test)
    set_target_properties(endpoint_test PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/test
    )
endif()

if(TARGET simple_test)
    set_target_properties(simple_test PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/test
    )
endif()