if(NOT PINKIE_WEB_OPENMPT_PREFIX)
    message(FATAL_ERROR "Use packaging/web/build.py to build the WebAssembly dependencies")
endif()
add_library(PkgConfig::OPENMPT STATIC IMPORTED)
set_target_properties(PkgConfig::OPENMPT PROPERTIES
    IMPORTED_LOCATION "${PINKIE_WEB_OPENMPT_PREFIX}/lib/libopenmpt.a"
    INTERFACE_INCLUDE_DIRECTORIES "${PINKIE_WEB_OPENMPT_PREFIX}/include")
add_library(Freetype::Freetype INTERFACE IMPORTED)
set_target_properties(Freetype::Freetype PROPERTIES
    INTERFACE_COMPILE_OPTIONS "--use-port=freetype"
    INTERFACE_LINK_OPTIONS "--use-port=freetype")
add_compile_options(-fexceptions)
add_link_options(-fexceptions)
