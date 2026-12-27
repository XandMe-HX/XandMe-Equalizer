# SpeexDSP 1.2.1, pinned to the Xiph release commit; BSD-style license.
FetchContent_Declare(speex
    URL https://github.com/xiph/speexdsp/archive/1b28a0f61bc31162979e1f26f3981fc3637095c8.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(speex)
set(speex_files preprocess.c mdf.c fftwrap.c filterbank.c smallft.c)
list(TRANSFORM speex_files PREPEND "${speex_SOURCE_DIR}/libspeexdsp/")
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/speex-generated")
file(WRITE "${CMAKE_BINARY_DIR}/speex-generated/speexdsp_config_types.h"
    "#pragma once\n#include <stdint.h>\ntypedef int16_t spx_int16_t;\ntypedef uint16_t spx_uint16_t;\ntypedef int32_t spx_int32_t;\ntypedef uint32_t spx_uint32_t;\n")
add_library(speexdsp STATIC ${speex_files})
target_include_directories(speexdsp PUBLIC "${speex_SOURCE_DIR}/include" "${CMAKE_BINARY_DIR}/speex-generated" PRIVATE "${speex_SOURCE_DIR}/libspeexdsp")
target_compile_definitions(speexdsp PRIVATE FLOATING_POINT USE_SMALLFT EXPORT= DISABLE_WARNINGS DISABLE_NOTIFICATIONS _CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES)
set_target_properties(speexdsp PROPERTIES C_STANDARD 11)
configure_file("${speex_SOURCE_DIR}/COPYING" "${CMAKE_BINARY_DIR}/SpeexDSP.txt" COPYONLY)
