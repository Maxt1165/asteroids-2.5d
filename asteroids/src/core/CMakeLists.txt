add_library(ast_core STATIC
    asset_loader.cpp
    audio.cpp
    engine.cpp
)

target_compile_features(ast_core PUBLIC cxx_std_20)
set_target_properties(ast_core PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(ast_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_link_libraries(ast_core PRIVATE raylib)

# Responsable: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-05 02:02:00 -05:00
# Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Hydrogen (Medium) | Fecha: 2026-12-10 00:17:52 -05:00
# Aporte: Lesly | Agente: Antigravity | Modelo: Gemini 4 Neon (Medium) | Fecha: 2026-12-10 17:39:01 -05:00
