cmake_minimum_required(VERSION 3.20)

project(Asteroids LANGUAGES CXX)

add_executable(asteroids main.cpp)
target_compile_features(asteroids PRIVATE cxx_std_20)
set_target_properties(asteroids PROPERTIES CXX_EXTENSIONS OFF)

add_subdirectory(pruebaMallas)
