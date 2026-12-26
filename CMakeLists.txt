cmake_minimum_required(VERSION 3.20)

project(kute
    VERSION 0.3.1
    DESCRIPTION "Modern texture-capable Qt6 Fusion alternative, Wayland blur/CSD engine, and KDE-integrated platform theme"
    LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_BUILD_RPATH_USE_ORIGIN ON)
set(QT_NO_PRIVATE_MODULE_WARNING ON)

include(GNUInstallDirs)

option(KUTE_BUILD_TESTS "Build automated unit and offscreen rendering tests" ON)
option(KUTE_ENABLE_KF6 "Enable optional KDE Frameworks 6 integration when found" ON)
option(KUTE_ENABLE_DBUS "Enable D-Bus live reload for XDG Portal and KDE KGlobalSettings" ON)
option(KUTE_ENABLE_WAYLAND_BLUR "Enable Wayland ext-background-effect-v1 and kde-blur compositor blur" ON)
option(KUTE_BUILD_WAYLAND_DECORATION "Build optional Wayland CSD decoration plugin when private headers are available" ON)
option(KUTE_INSTALL_GTK_THEME "Install optional Kute GTK 3/4 theme files" OFF)

add_compile_options(
    $<$<COMPILE_LANGUAGE:CXX>:-Wall>
    $<$<COMPILE_LANGUAGE:CXX>:-Wextra>
    $<$<COMPILE_LANGUAGE:CXX>:-Wpedantic>
)

find_package(Qt6 6.4 CONFIG REQUIRED COMPONENTS Core Gui Widgets)
find_package(Qt6 6.4 CONFIG OPTIONAL_COMPONENTS Svg DBus QuickControls2 WaylandClient Test)
find_package(ZLIB QUIET)

if(Qt6_VERSION VERSION_GREATER_EQUAL 6.10)
    find_package(Qt6 6.10 CONFIG REQUIRED COMPONENTS GuiPrivate OPTIONAL_COMPONENTS WidgetsPrivate WaylandClientPrivate)
endif()

if(KUTE_ENABLE_KF6)
    find_package(KF6Config CONFIG QUIET)
    find_package(KF6ColorScheme CONFIG QUIET)
    find_package(KF6IconThemes CONFIG QUIET)
endif()

set(KUTE_HAVE_WAYLAND_BLUR OFF)
if(KUTE_ENABLE_WAYLAND_BLUR)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(WAYLAND_CLIENT QUIET IMPORTED_TARGET wayland-client)
    endif()
    find_program(WAYLAND_SCANNER_EXECUTABLE NAMES wayland-scanner)
    if(WAYLAND_CLIENT_FOUND AND WAYLAND_SCANNER_EXECUTABLE)
        set(KUTE_HAVE_WAYLAND_BLUR ON)
    endif()
endif()

set(KUTE_HAVE_WAYLAND_DECORATION OFF)
if(KUTE_BUILD_WAYLAND_DECORATION AND Qt6WaylandClient_FOUND)
    find_path(QT6_WAYLAND_DECORATION_HEADER
        NAMES QtWaylandClient/private/qwaylandabstractdecoration_p.h
        HINTS
            ${Qt6WaylandClient_PRIVATE_INCLUDE_DIRS}
            "/usr/include/qt6/QtWaylandClient/${Qt6_VERSION}"
            "/usr/include/x86_64-linux-gnu/qt6/QtWaylandClient/${Qt6_VERSION}"
    )
    if(QT6_WAYLAND_DECORATION_HEADER)
        set(KUTE_HAVE_WAYLAND_DECORATION ON)
    endif()
endif()

# Resolve Qt6 plugin installation directory
if(NOT DEFINED PLUGINDIR)
    find_program(QT_QTPATHS_EXECUTABLE NAMES qtpaths6 qtpaths)
    if(QT_QTPATHS_EXECUTABLE)
        execute_process(
            COMMAND "${QT_QTPATHS_EXECUTABLE}" --plugin-dir
            OUTPUT_VARIABLE PLUGINDIR
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
        )
    endif()
    if(NOT PLUGINDIR)
        set(PLUGINDIR "${CMAKE_INSTALL_LIBDIR}/qt6/plugins")
    endif()
endif()

set(KUTE_DATADIR "${CMAKE_INSTALL_FULL_DATADIR}/kute")
add_compile_definitions(
    KUTE_VERSION="${PROJECT_VERSION}"
    KUTE_DATADIR="${KUTE_DATADIR}"
    QT_NO_CAST_FROM_ASCII
    QT_NO_CAST_TO_ASCII
)

message(STATUS "=== Kute ${PROJECT_VERSION} Configuration ===")
message(STATUS "  Qt6 version          : ${Qt6_VERSION}")
message(STATUS "  Plugin install dir   : ${PLUGINDIR}")
message(STATUS "  Qt6::Svg             : ${Qt6Svg_FOUND}")
message(STATUS "  ZLIB (.svgz icons)   : ${ZLIB_FOUND}")
message(STATUS "  Qt6::DBus            : ${Qt6DBus_FOUND}")
message(STATUS "  Qt6::QuickControls2  : ${Qt6QuickControls2_FOUND}")
message(STATUS "  Wayland Blur (ext+kde): ${KUTE_HAVE_WAYLAND_BLUR}")
message(STATUS "  Wayland CSD Plugin   : ${KUTE_HAVE_WAYLAND_DECORATION}")
message(STATUS "  KF6::ConfigCore      : ${KF6Config_FOUND}")
message(STATUS "  KF6::ColorScheme     : ${KF6ColorScheme_FOUND}")
message(STATUS "  KF6::IconThemes      : ${KF6IconThemes_FOUND}")

add_subdirectory(src/common)
add_subdirectory(src/style)
add_subdirectory(src/platformtheme)
add_subdirectory(src/config)

if(KUTE_HAVE_WAYLAND_DECORATION)
    add_subdirectory(src/decoration)
endif()

if(KUTE_BUILD_TESTS AND Qt6Test_FOUND)
    enable_testing()
    add_subdirectory(tests)
endif()

install(DIRECTORY data/colors DESTINATION "${CMAKE_INSTALL_DATADIR}/kute")
install(DIRECTORY data/textures DESTINATION "${CMAKE_INSTALL_DATADIR}/kute")
if(KUTE_INSTALL_GTK_THEME)
    install(DIRECTORY data/gtk/Kute DESTINATION "${CMAKE_INSTALL_DATADIR}/themes")
    install(FILES data/gtk/LICENSE-adw-gtk3 DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/kute")
endif()
