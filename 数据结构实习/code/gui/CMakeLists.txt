find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(mst_gui
    main.cpp
    main_window.cpp
    graph_canvas.cpp
    theme.cpp
)

set_target_properties(mst_gui PROPERTIES WIN32_EXECUTABLE TRUE)

target_include_directories(mst_gui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(mst_gui PRIVATE
    mst_core
    Qt6::Widgets
)

if (MSVC)
    target_compile_options(mst_gui PRIVATE /utf-8)
else()
    target_compile_options(mst_gui PRIVATE
        -finput-charset=UTF-8
        -fexec-charset=UTF-8
    )
endif()
