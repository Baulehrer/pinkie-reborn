set_target_properties(pinkie PROPERTIES OUTPUT_NAME Pinkie-Reborn SUFFIX ".html")
target_link_options(pinkie PRIVATE
    "--shell-file=${PINKIE_WEB_SHELL}"
    "--embed-file=${CMAKE_CURRENT_SOURCE_DIR}/resources/fonts@/resources/fonts"
    "--embed-file=${CMAKE_CURRENT_SOURCE_DIR}/resources/licenses@/resources/licenses"
    -sASYNCIFY=1 -sASYNCIFY_STACK_SIZE=131072
    -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=67108864 -sSTACK_SIZE=4194304
    -sSINGLE_FILE=1 -sSINGLE_FILE_BINARY_ENCODE=0 -sFORCE_FILESYSTEM=1 -lidbfs.js
    "-sEXPORTED_FUNCTIONS=['_main','_pinkie_web_import','_pinkie_web_ready','_pinkie_web_import_save','_pinkie_web_save_slot','_pinkie_web_save_path']"
    "-sEXPORTED_RUNTIME_METHODS=['FS','ENV','ccall','callMain']")
set_property(TARGET pinkie APPEND PROPERTY LINK_DEPENDS
    "${PINKIE_WEB_SHELL}")
