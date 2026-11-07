cmake_minimum_required(VERSION 3.20)

project(EjemploExportarOBJ LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(ejemplo_obj main.cpp)

# Reutiliza las estructuras Vec3, Vertex y Mesh del proyecto.
target_include_directories(ejemplo_obj PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../src)
