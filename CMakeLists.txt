cmake_minimum_required(VERSION 3.20)
project(FactoryGame)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# === Output folder ===
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)

# === Include paths ===
include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(${CMAKE_SOURCE_DIR}/src)

set(SOURCES
    # Entry point
    src/main.cpp

    # Levels
    src/levels/level_registry.cpp
    src/levels/map_creator_export.cpp
    src/levels/map_text_io.cpp
    src/levels/tutorial_archipelago.cpp
    src/levels/tutorial_island.cpp

    # Systems
    src/systems/level_system.cpp
    src/systems/map_creator_system.cpp
)

# === SDL3 ===
set(SDL3_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/include")
set(SDL3_LIBRARY "${CMAKE_SOURCE_DIR}/lib/libSDL3.a")
set(SDL3_IMAGE_LIBRARY "${CMAKE_SOURCE_DIR}/lib/libSDL3_image.a")
set(SDL3_TTF_BUNDLE "${CMAKE_SOURCE_DIR}/lib/libsdl3_ttf_bundle.a")

include_directories(${SDL3_INCLUDE_DIR})

# === Build executable ===
add_executable(FactoryGame ${SOURCES})

add_executable(MapBaker
    src/levels/map_baker.cpp
    src/levels/map_text_io.cpp
)

# === Link libraries ===
target_link_libraries(FactoryGame
    ${SDL3_IMAGE_LIBRARY}
    ${SDL3_TTF_BUNDLE}
    ${SDL3_LIBRARY}
    winmm
    imm32
    setupapi
    version
    user32
    gdi32
    shell32
    ole32
    hid
    rpcrt4
    dwrite
)

# === Copy assets (runs every build) ===
add_custom_target(copy_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/assets
    COMMENT "Copying assets..."
)

add_custom_target(copy_maps ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/src/maps
        ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/src/maps
    COMMENT "Copying maps..."
)

add_dependencies(FactoryGame copy_assets copy_maps)
add_dependencies(MapBaker copy_maps)
