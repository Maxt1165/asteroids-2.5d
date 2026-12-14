cmake_minimum_required(VERSION 3.20)

project(Asteroids LANGUAGES C CXX)

include(FetchContent)

find_package(raylib 5.0 QUIET)
if(NOT raylib_FOUND)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        raylib
        URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(raylib)
endif()

add_subdirectory(src/core)

add_library(ast_music STATIC
    src/core/music_player.cpp
)
target_compile_features(ast_music PUBLIC cxx_std_20)
set_target_properties(ast_music PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(ast_music PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(ast_music PRIVATE raylib)

add_library(ast_geometry STATIC
    src/geometry/AsteroidGenerator.cpp
    src/geometry/ObjExporter.cpp
    src/geometry/ObjLoader.cpp
)
target_compile_features(ast_geometry PUBLIC cxx_std_20)
set_target_properties(ast_geometry PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(ast_geometry PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

add_library(ast_render STATIC
    src/render/rasterizer.cpp
)
target_compile_features(ast_render PUBLIC cxx_std_20)
set_target_properties(ast_render PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(ast_render PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

# Modulo solo-cabecera por ahora; cambiar INTERFACE a STATIC al agregar .cpp propios
# (sin incluir los ejecutables independientes prueba_*.cpp).
add_library(ast_systems INTERFACE)
target_compile_features(ast_systems INTERFACE cxx_std_20)
target_include_directories(ast_systems INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/src")

add_executable(asteroids main.cpp)
target_compile_features(asteroids PRIVATE cxx_std_20)
set_target_properties(asteroids PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(asteroids PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(asteroids PRIVATE ast_core ast_music ast_geometry ast_render ast_systems)

if(MINGW)
    target_link_options(asteroids PRIVATE -static)
endif()

add_subdirectory(pruebaMallas)

add_executable(prueba_billboard src/systems/prueba_billboard.cpp)
target_compile_features(prueba_billboard PRIVATE cxx_std_20)
set_target_properties(prueba_billboard PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(prueba_billboard PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(prueba_billboard PRIVATE ast_core)


add_executable(prueba_entities src/systems/prueba_entities.cpp)
target_compile_features(prueba_entities PRIVATE cxx_std_20)
set_target_properties(prueba_entities PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(prueba_entities PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(prueba_entities PRIVATE ast_core)



add_executable(prueba_hud_anim src/systems/prueba_hud_anim.cpp)
target_compile_features(prueba_hud_anim PRIVATE cxx_std_20)
set_target_properties(prueba_hud_anim PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(prueba_hud_anim PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(prueba_hud_anim PRIVATE ast_core)



add_executable(prueba_render
    src/render/prueba_render.cpp
    src/render/rasterizer.cpp
    src/geometry/AsteroidGenerator.cpp
)
target_compile_features(prueba_render PRIVATE cxx_std_20)
set_target_properties(prueba_render PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(prueba_render PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(prueba_render PRIVATE ast_core)

add_executable(prueba_math src/math/prueba_math.cpp)
target_compile_features(prueba_math PRIVATE cxx_std_20)
set_target_properties(prueba_math PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(prueba_math PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")




# Responsable: MaxAl | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-11-19 14:52:00 -05:00
# Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-05 02:03:00 -05:00
# Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-10 00:22:41 -05:00
# Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 16:18:17 -05:00
