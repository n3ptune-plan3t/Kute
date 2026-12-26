add_library(kute-common SHARED
    kuteconfig.h
    kuteconfig.cpp
    kdecolorscheme.h
    kdecolorscheme.cpp
    svgcoloriconengine.h
    svgcoloriconengine.cpp
    gtksettings.h
    gtksettings.cpp
)

set_target_properties(kute-common PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
    EXPORT_NAME Common
)

target_include_directories(kute-common
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
)

target_link_libraries(kute-common
    PUBLIC
        Qt6::Core
        Qt6::Gui
    PRIVATE
        $<TARGET_NAME_IF_EXISTS:Qt6::Svg>
        $<TARGET_NAME_IF_EXISTS:KF6::ConfigCore>
        $<TARGET_NAME_IF_EXISTS:KF6::ColorScheme>
        $<TARGET_NAME_IF_EXISTS:ZLIB::ZLIB>
)

target_compile_definitions(kute-common
    PRIVATE
        KUTE_COMMON_BUILD
        $<$<TARGET_EXISTS:Qt6::Svg>:KUTE_HAS_SVG>
        $<$<TARGET_EXISTS:KF6::ConfigCore>:KUTE_HAS_KF6_CONFIG>
        $<$<TARGET_EXISTS:KF6::ColorScheme>:KUTE_HAS_KF6_COLORSCHEME>
        $<$<TARGET_EXISTS:ZLIB::ZLIB>:KUTE_HAS_ZLIB>
)

if(KUTE_ENABLE_DBUS AND TARGET Qt6::DBus)
    target_link_libraries(kute-common PRIVATE Qt6::DBus)
    target_compile_definitions(kute-common PRIVATE KUTE_HAS_DBUS)
endif()

install(TARGETS kute-common
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
)
