add_executable(davey_style_test
    DaveyStyleTest.cpp
)

target_link_libraries(davey_style_test
    PRIVATE
        davey_style
        Qt6::Test
)

target_compile_definitions(davey_style_test
    PRIVATE
        DAVEY_PLUGIN_DIR="${CMAKE_BINARY_DIR}/plugins"
)

add_dependencies(davey_style_test davey)

add_test(NAME davey_style_test COMMAND davey_style_test)
set_tests_properties(davey_style_test PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
