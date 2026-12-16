add_executable(test_kute
    test_kute.cpp
)

target_include_directories(test_kute
    PRIVATE
        ${CMAKE_SOURCE_DIR}/src/common
        ${CMAKE_SOURCE_DIR}/src/style
        ${CMAKE_SOURCE_DIR}/src/platformtheme
)

target_link_libraries(test_kute
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::Test
        $<TARGET_NAME_IF_EXISTS:Qt6::Svg>
        kute-common
)

target_sources(test_kute
    PRIVATE
        ${CMAKE_SOURCE_DIR}/src/style/textureengine.cpp
        ${CMAKE_SOURCE_DIR}/src/style/kuteanimator.cpp
        ${CMAKE_SOURCE_DIR}/src/style/kutestyle.cpp
        ${CMAKE_SOURCE_DIR}/src/platformtheme/waylandblur.cpp
)

target_compile_definitions(test_kute
    PRIVATE
        KUTE_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
        $<$<TARGET_EXISTS:Qt6::Svg>:KUTE_HAS_SVG>
)

add_test(NAME KuteUnitTests COMMAND test_kute)
set_tests_properties(KuteUnitTests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
