add_library(davey_style STATIC
    style/DaveyStyle.h
    style/DaveyStyle.cpp
    style/StyleHelpers.h
    style/StyleHelpers.cpp
    style/controls/MenuBarStyle.h
    style/controls/MenuBarStyle.cpp
    style/controls/MenuStyle.h
    style/controls/MenuStyle.cpp
    style/controls/PaletteStyle.h
    style/controls/PaletteStyle.cpp
    style/controls/PopoverStyle.h
    style/controls/PopoverStyle.cpp
    style/controls/ProgressStyle.h
    style/controls/ProgressStyle.cpp
    style/controls/RadioButtonStyle.h
    style/controls/RadioButtonStyle.cpp
    style/controls/SearchFieldStyle.h
    style/controls/SearchFieldStyle.cpp
    style/controls/ScrollbarStyle.h
    style/controls/ScrollbarStyle.cpp
    style/controls/SidebarStyle.h
    style/controls/SidebarStyle.cpp
    style/controls/SliderStyle.h
    style/controls/SliderStyle.cpp
    style/controls/SpinBoxStyle.h
    style/controls/SpinBoxStyle.cpp
    style/controls/SwitchStyle.h
    style/controls/SwitchStyle.cpp
    style/controls/TabBarStyle.h
    style/controls/TabBarStyle.cpp
    style/controls/TitleBarStyle.h
    style/controls/TitleBarStyle.cpp
    style/controls/ToolBarStyle.h
    style/controls/ToolBarStyle.cpp
    style/controls/WindowStyle.h
    style/controls/WindowStyle.cpp
    style/controls/ButtonStyle.h
    style/controls/ButtonStyle.cpp
    style/controls/CheckBoxStyle.h
    style/controls/CheckBoxStyle.cpp
    style/controls/ColorWellStyle.h
    style/controls/ColorWellStyle.cpp
    style/controls/ComboBoxStyle.h
    style/controls/ComboBoxStyle.cpp
    style/controls/DialogStyle.h
    style/controls/DialogStyle.cpp
    style/controls/DisclosureStyle.h
    style/controls/DisclosureStyle.cpp
    style/controls/GroupBoxStyle.h
    style/controls/GroupBoxStyle.cpp
    style/controls/TextFieldStyle.h
    style/controls/TextFieldStyle.cpp
    style/controls/TooltipStyle.h
    style/controls/TooltipStyle.cpp
)

target_include_directories(davey_style
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(davey_style
    PUBLIC
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
    PRIVATE
        KF6::WindowSystem
)

set_target_properties(davey_style PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)

add_library(davey MODULE
    plugin/DaveyStylePlugin.h
    plugin/DaveyStylePlugin.cpp
)

target_link_libraries(davey
    PRIVATE
        davey_style
)

set_target_properties(davey PROPERTIES
    PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/styles"
)

if(DEFINED KDE_INSTALL_QTPLUGINDIR)
    set(DAVEY_STYLE_INSTALL_DIR "${KDE_INSTALL_QTPLUGINDIR}/styles")
else()
    set(DAVEY_STYLE_INSTALL_DIR "${CMAKE_INSTALL_LIBDIR}/qt6/plugins/styles")
endif()

install(TARGETS davey
    LIBRARY DESTINATION "${DAVEY_STYLE_INSTALL_DIR}"
)

if(BUILD_PREVIEW)
    add_executable(davey-preview
        preview/main.cpp
    )

    target_link_libraries(davey-preview
        PRIVATE
            davey_style
    )

    set_target_properties(davey-preview PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )
endif()
