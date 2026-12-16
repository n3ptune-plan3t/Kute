add_library(kute-style MODULE
    textureengine.h
    textureengine.cpp
    kuteanimator.h
    kuteanimator.cpp
    kutestyle.h
    kutestyle.cpp
    styleplugin.cpp
    kute.json
)

set_target_properties(kute-style PROPERTIES
    OUTPUT_NAME kute
)

target_link_libraries(kute-style
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        $<TARGET_NAME_IF_EXISTS:Qt6::Svg>
        kute-common
)

target_compile_definitions(kute-style
    PRIVATE
        $<$<TARGET_EXISTS:Qt6::Svg>:KUTE_HAS_SVG>
)

install(TARGETS kute-style
    LIBRARY DESTINATION "${PLUGINDIR}/styles"
)
