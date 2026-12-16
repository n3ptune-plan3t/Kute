set(PLATFORMTHEME_SRCS
    kuteplatformtheme.h
    kuteplatformtheme.cpp
    waylandblur.h
    waylandblur.cpp
    main.cpp
    kute.json
)

if(KUTE_HAVE_WAYLAND_BLUR)
    set(EXT_BLUR_XML "${CMAKE_SOURCE_DIR}/protocols/ext-background-effect-v1.xml")
    set(KDE_BLUR_XML "${CMAKE_SOURCE_DIR}/protocols/kde-blur.xml")

    set(EXT_BLUR_H "${CMAKE_CURRENT_BINARY_DIR}/ext-background-effect-v1-client-protocol.h")
    set(EXT_BLUR_C "${CMAKE_CURRENT_BINARY_DIR}/ext-background-effect-v1-client-protocol.c")
    set(KDE_BLUR_H "${CMAKE_CURRENT_BINARY_DIR}/kde-blur-client-protocol.h")
    set(KDE_BLUR_C "${CMAKE_CURRENT_BINARY_DIR}/kde-blur-client-protocol.c")

    add_custom_command(
        OUTPUT "${EXT_BLUR_H}"
        COMMAND "${WAYLAND_SCANNER_EXECUTABLE}" client-header "${EXT_BLUR_XML}" "${EXT_BLUR_H}"
        DEPENDS "${EXT_BLUR_XML}"
        COMMENT "Generating Wayland client header for ext-background-effect-v1"
    )
    add_custom_command(
        OUTPUT "${EXT_BLUR_C}"
        COMMAND "${WAYLAND_SCANNER_EXECUTABLE}" private-code "${EXT_BLUR_XML}" "${EXT_BLUR_C}"
        DEPENDS "${EXT_BLUR_XML}"
        COMMENT "Generating Wayland protocol glue for ext-background-effect-v1"
    )
    add_custom_command(
        OUTPUT "${KDE_BLUR_H}"
        COMMAND "${WAYLAND_SCANNER_EXECUTABLE}" client-header "${KDE_BLUR_XML}" "${KDE_BLUR_H}"
        DEPENDS "${KDE_BLUR_XML}"
        COMMENT "Generating Wayland client header for kde-blur"
    )
    add_custom_command(
        OUTPUT "${KDE_BLUR_C}"
        COMMAND "${WAYLAND_SCANNER_EXECUTABLE}" private-code "${KDE_BLUR_XML}" "${KDE_BLUR_C}"
        DEPENDS "${KDE_BLUR_XML}"
        COMMENT "Generating Wayland protocol glue for kde-blur"
    )

    list(APPEND PLATFORMTHEME_SRCS
        "${EXT_BLUR_H}" "${EXT_BLUR_C}"
        "${KDE_BLUR_H}" "${KDE_BLUR_C}"
    )
endif()

add_library(kute-platformtheme MODULE ${PLATFORMTHEME_SRCS})

set_target_properties(kute-platformtheme PROPERTIES
    OUTPUT_NAME kute
)

target_link_libraries(kute-platformtheme
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::GuiPrivate
        Qt6::Widgets
        $<TARGET_NAME_IF_EXISTS:Qt6::WidgetsPrivate>
        $<TARGET_NAME_IF_EXISTS:Qt6::DBus>
        $<TARGET_NAME_IF_EXISTS:Qt6::QuickControls2>
        $<TARGET_NAME_IF_EXISTS:KF6::IconThemes>
        $<$<BOOL:${KUTE_HAVE_WAYLAND_BLUR}>:PkgConfig::WAYLAND_CLIENT>
        kute-common
)

target_compile_definitions(kute-platformtheme
    PRIVATE
        $<$<TARGET_EXISTS:Qt6::DBus>:KUTE_HAS_DBUS>
        $<$<TARGET_EXISTS:Qt6::QuickControls2>:KUTE_HAS_QUICKCONTROLS2>
        $<$<TARGET_EXISTS:KF6::IconThemes>:KUTE_HAS_KF6_ICONTHEMES>
        $<$<BOOL:${KUTE_HAVE_WAYLAND_BLUR}>:KUTE_HAS_WAYLAND_BLUR>
)

install(TARGETS kute-platformtheme
    LIBRARY DESTINATION "${PLUGINDIR}/platformthemes"
)
