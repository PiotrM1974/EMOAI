cmake_minimum_required(VERSION 3.16)
set(WAVESHARE_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../vendor/waveshare/waveshareteam-ESP32-C6-Touch-AMOLED-2.16-2945437/02_Example/ESP-IDF-v5.5.3" CACHE PATH "Pinned Waveshare examples")
set(EXTRA_COMPONENT_DIRS
    "${WAVESHARE_ROOT}/07_Audio_Test/components/port_bsp"
    "${WAVESHARE_ROOT}/07_Audio_Test/components/pmicpower"
    "${WAVESHARE_ROOT}/07_Audio_Test/components/ExternLib/codec_board"
    "${CMAKE_CURRENT_LIST_DIR}/components/app_bsp")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(emoai)

# The component manager resolves SUBST paths to Unicode Windows paths. GNU ld
# cannot open that prebuilt archive through its response file. Keep the same
# downloaded library but address it through the build's ASCII source path.
if(CMAKE_HOST_WIN32)
    idf_component_get_property(jpeg_component espressif__esp_new_jpeg COMPONENT_LIB)
    get_target_property(jpeg_links ${jpeg_component} INTERFACE_LINK_LIBRARIES)
    list(TRANSFORM jpeg_links REPLACE "^esp_new_jpeg$"
        "${CMAKE_CURRENT_LIST_DIR}/managed_components/espressif__esp_new_jpeg/lib/esp32c6/libesp_new_jpeg.a")
    set_property(TARGET ${jpeg_component} PROPERTY INTERFACE_LINK_LIBRARIES "${jpeg_links}")
endif()
