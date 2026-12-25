cmake_minimum_required(VERSION 3.16)

project(shared_printer_petri_net LANGUAGES CXX)

add_executable(shared_printer
    src/main.cpp
)

target_compile_features(shared_printer PRIVATE cxx_std_17)

if (MSVC)
    target_compile_options(shared_printer PRIVATE /W4 /WX /utf-8)
else()
    target_compile_options(shared_printer PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
