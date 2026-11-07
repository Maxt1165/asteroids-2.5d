cmake_minimum_required(VERSION 3.20)

project(GPC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(raylib)

add_executable(GPC 
    src/main.cpp
    src/bresenham.cpp
    src/circulo.cpp
    src/dda.cpp
    src/elipse.cpp
    src/floodFill.cpp 
    src/scanLine.cpp  
)

if(MINGW)
    target_link_options(GPC PRIVATE
        -static-libgcc
        -static-libstdc++
    )
endif()
target_link_libraries(GPC PRIVATE raylib)
