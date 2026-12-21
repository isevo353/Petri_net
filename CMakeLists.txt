cmake_minimum_required(VERSION 3.16)

project(readers_writers_petri_net LANGUAGES CXX)

add_executable(readers_writers
    src/main.cpp
)

target_compile_features(readers_writers PRIVATE cxx_std_17)

if (MSVC)
    target_compile_options(readers_writers PRIVATE /W4 /WX)
else()
    target_compile_options(readers_writers PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
