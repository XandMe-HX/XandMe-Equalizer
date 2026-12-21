# Source list from Xiph's Makefile.am. The weights are covered by model_version.
FetchContent_Declare(xiph
    URL https://github.com/xiph/rnnoise/archive/70f1d256acd4b34a572f999a05c87bf00b67730d.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(xiph)
file(READ "${xiph_SOURCE_DIR}/model_version" model)
string(STRIP "${model}" model)
if(NOT model STREQUAL "0a8755f8e2d834eff6a54714ecc7d75f9932e845df35f8b59bc52a7cfe6e8b37")
    message(FATAL_ERROR "Unexpected RNNoise model")
endif()
set(weights "${CMAKE_BINARY_DIR}/rnnoise-weights.tar.gz")
file(DOWNLOAD "https://media.xiph.org/rnnoise/models/rnnoise_data-${model}.tar.gz"
    "${weights}" EXPECTED_HASH "SHA256=${model}" TLS_VERIFY ON TIMEOUT 150)
file(ARCHIVE_EXTRACT INPUT "${weights}" DESTINATION "${xiph_SOURCE_DIR}"
)
set(files denoise.c rnn.c pitch.c kiss_fft.c celt_lpc.c nnet.c nnet_default.c
          parse_lpcnet_weights.c rnnoise_data.c rnnoise_tables.c)
list(TRANSFORM files PREPEND "${xiph_SOURCE_DIR}/src/")
add_library(rnnoise STATIC ${files})
target_include_directories(rnnoise PUBLIC "${xiph_SOURCE_DIR}/include" PRIVATE "${xiph_SOURCE_DIR}/src")
target_compile_definitions(rnnoise PRIVATE _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS)
# Use Xiph's CPU dispatch. Only one translation unit is compiled with /arch:AVX2.
# The default path still works on x64 CPUs without AVX2 or SSE4.1.
option(XM_SIMD "Select neural-network kernels at runtime on Windows x64" ON)
if(XM_SIMD AND MSVC AND CMAKE_GENERATOR_PLATFORM STREQUAL "x64")
    set(x86 "${xiph_SOURCE_DIR}/src/x86")
    target_compile_definitions(rnnoise PRIVATE RNN_ENABLE_X86_RTCD)
    target_sources(rnnoise PRIVATE "${x86}/x86cpu.c" "${x86}/x86_dnn_map.c"
        "${x86}/nnet_sse4_1.c" "${x86}/nnet_avx2.c")
    set_source_files_properties("${x86}/nnet_sse4_1.c" "${x86}/nnet_avx2.c" PROPERTIES
        COMPILE_DEFINITIONS "OPUS_X86_MAY_HAVE_SSE;OPUS_X86_MAY_HAVE_SSE2;OPUS_X86_MAY_HAVE_SSE4_1")
    set_source_files_properties("${x86}/nnet_avx2.c" PROPERTIES COMPILE_OPTIONS "/arch:AVX2")
endif()
set_target_properties(rnnoise PROPERTIES C_STANDARD 11)
configure_file("${xiph_SOURCE_DIR}/COPYING" "${CMAKE_BINARY_DIR}/RNNoise.txt" COPYONLY)
