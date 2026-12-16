add_executable(kute-config
    configwindow.h
    configwindow.cpp
    main.cpp
    ../style/textureengine.cpp
    ../style/kuteanimator.cpp
    ../style/kutestyle.cpp
)

target_include_directories(kute-config
    PRIVATE
        ${CMAKE_SOURCE_DIR}/src/style
)

target_link_libraries(kute-config
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        $<TARGET_NAME_IF_EXISTS:Qt6::Svg>
        kute-common
)

target_compile_definitions(kute-config
    PRIVATE
        $<$<TARGET_EXISTS:Qt6::Svg>:KUTE_HAS_SVG>
)

add_executable(kute-ctl
    ctl_main.cpp
)

target_link_libraries(kute-ctl
    PRIVATE
        Qt6::Core
        Qt6::Gui
        kute-common
)

install(TARGETS kute-config kute-ctl
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)

install(FILES kute-config.desktop
    DESTINATION "${CMAKE_INSTALL_DATADIR}/applications"
)
