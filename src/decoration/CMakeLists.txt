add_library(kute-decoration MODULE
    main.cpp
    kutedecoration.h
    kutedecoration.cpp
    ${CMAKE_SOURCE_DIR}/src/style/textureengine.cpp
)

set_target_properties(kute-decoration PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "kute-decoration"
)

target_include_directories(kute-decoration
    PRIVATE
        ${CMAKE_SOURCE_DIR}/src/common
        ${CMAKE_SOURCE_DIR}/src/style
        ${QT6_WAYLAND_DECORATION_HEADER}
        ${Qt6WaylandClient_PRIVATE_INCLUDE_DIRS}
)

target_link_libraries(kute-decoration
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::WaylandClient
        $<TARGET_NAME_IF_EXISTS:Qt6::WaylandClientPrivate>
        $<TARGET_NAME_IF_EXISTS:Qt6::Svg>
        kute-common
)

target_compile_definitions(kute-decoration
    PRIVATE
        $<$<TARGET_EXISTS:Qt6::Svg>:KUTE_HAS_SVG>
)

install(TARGETS kute-decoration
    LIBRARY DESTINATION "${PLUGINDIR}/wayland-decoration-client"
)
