add_executable(kute-config
    configwindow.h
    configwindow.cpp
    main.cpp
)

target_link_libraries(kute-config
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        kute-common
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
