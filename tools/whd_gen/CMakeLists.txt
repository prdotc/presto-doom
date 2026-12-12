cmake_minimum_required(VERSION 3.16)
project(presto_wad_converter LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(engine "${CMAKE_CURRENT_SOURCE_DIR}/../../build/rp2040-doom/src")
add_subdirectory("${engine}/adpcm-xq" adpcm)
add_subdirectory("${engine}/whd_gen" whd_gen)
# The pinned converter uses fixed-width integer names without their header.
target_compile_options(whd_gen PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:SHELL:-include stdint.h>")

# The pinned converter uses the historical "template" disambiguator on
# calls with deduced arguments. Newer Clang diagnoses this by default.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 19)
    target_compile_options(whd_gen PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-Wno-missing-template-arg-list-after-template-kw>)
endif()
