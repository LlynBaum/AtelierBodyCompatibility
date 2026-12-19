cmake_minimum_required(VERSION 3.24)
project(AtelierBodyCompat VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../deps/RED4ext.SDK" "${CMAKE_CURRENT_BINARY_DIR}/RED4ext.SDK" EXCLUDE_FROM_ALL)

add_library(AtelierBodyCompat SHARED
    src/Main.cpp
    src/Scanner.cpp
    src/Scanner.hpp
)

target_link_libraries(AtelierBodyCompat PRIVATE RED4ext::SDK)
target_compile_definitions(AtelierBodyCompat PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)

if(MSVC)
    target_compile_options(AtelierBodyCompat PRIVATE /W3 /MP /utf-8)
endif()

set_target_properties(AtelierBodyCompat PROPERTIES
    OUTPUT_NAME "AtelierBodyCompat"
)
