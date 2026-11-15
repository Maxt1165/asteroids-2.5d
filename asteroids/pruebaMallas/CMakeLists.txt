cmake_minimum_required(VERSION 3.20)

project(PruebaMallas LANGUAGES CXX)

add_executable(pruebaMallas main.cpp src/structs.cpp)
target_compile_features(pruebaMallas PRIVATE cxx_std_20)
set_target_properties(pruebaMallas PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(pruebaMallas PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
