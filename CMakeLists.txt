cmake_minimum_required(VERSION 3.20)
project(FactoryGame)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# === Output folder ===
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)

# === Include paths ===
include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(${CMAKE_SOURCE_DIR}/src)

# === Source files ===
file(GLOB_RECURSE SOURCES "${CMAKE_SOURCE_DIR}/src/*.cpp")

# === SDL3 ===
set(SDL3_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/include")
set(SDL3_LIBRARY "${CMAKE_SOURCE_DIR}/lib/libSDL3.a")
set(SDL3_IMAGE_LIBRARY "${CMAKE_SOURCE_DIR}/lib/libSDL3_image.a")
set(LIB_PNG "${CMAKE_SOURCE_DIR/lib/libpng.a}")
set(LIB_Z "${CMAKE_SOURCE_DIR}/lib/libz.a")

include_directories(${SDL3_INCLUDE_DIR})

# === Build executable ===
add_executable(FactoryGame ${SOURCES})

# === Link libraries ===
target_link_libraries(FactoryGame
    ${SDL3_IMAGE_LIBRARY}
    ${SDL3_LIBRARY}
    ${LIB_PNG}
    ${LIB_Z}
    winmm
    imm32
    setupapi
    version
    user32
    gdi32
    shell32
    ole32
    hid
)

# === Copy assets (runs every build) ===
add_custom_target(copy_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/images
        ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/images
    COMMENT "Copying assets..."
)

add_dependencies(FactoryGame copy_assets)