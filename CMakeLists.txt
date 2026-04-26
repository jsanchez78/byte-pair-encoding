cmake_minimum_required(VERSION 3.28)

project(byte_pair_encoding LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_GENERATOR MATCHES "Ninja|Visual Studio")
    message(FATAL_ERROR
        "C++20 modules require a generator with module dependency scanning.\n"
        "Use: cmake -G Ninja -S . -B build\n"
        "If Ninja is missing, install it first."
    )
endif()

add_library(bpe_compress)

target_sources(bpe_compress
    PUBLIC
        FILE_SET CXX_MODULES FILES
            src/bpe.cppm
            src/compress.cppm
            src/endian.cppm
)
target_sources(bpe_compress PRIVATE src/compress.cc src/endian.cc)

target_compile_features(bpe_compress PUBLIC cxx_std_23)

target_compile_options(bpe_compress
    PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive->
        $<$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>>:-Wall -Wextra -Wpedantic>
)

add_executable(bpe src/bpe.cc)
target_link_libraries(bpe PRIVATE bpe_compress)

message(STATUS "Configured: bpe_compress (library), bpe (tool)")
