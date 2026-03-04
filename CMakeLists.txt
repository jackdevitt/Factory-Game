cmake_minimum_required(VERSION 3.20)
project(FactoryGame)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# === Include paths ===
include_directories(${CMAKE_SOURCE_DIR}/include)

# === Auto-detect all .cpp files ===
file(GLOB_RECURSE SOURCES "${CMAKE_SOURCE_DIR}/src/*.cpp")
if(NOT SOURCES)
    message(FATAL_ERROR "No source files found in src/")
endif()

# === Output folder ===
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)

# === SDL3 Static ===
# Make sure you point to the folder containing SDL3 headers and libSDL3.a
set(SDL3_INCLUDE_DIRS "${CMAKE_SOURCE_DIR}/include")
set(SDL3_LIBRARIES "${CMAKE_SOURCE_DIR}/lib/libSDL3.a")

include_directories(${SDL3_INCLUDE_DIRS})

# === Build executable ===
add_executable(FactoryGame ${SOURCES})

# Copy images folder to the output directory after building
add_custom_command(TARGET FactoryGame POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_SOURCE_DIR}/images"           # Source images folder
    "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/images"  # Destination in output/
)

# Link SDL3 static + required Windows system libs
target_link_libraries(FactoryGame
    ${SDL3_LIBRARIES}
    winmm      # Timer
    imm32      # IME / keyboard input
    setupapi   # Device enumeration
    version    # Version info functions
    user32     # Windows GUI
    gdi32      # Graphics
    shell32    # Shell utilities
    ole32      # COM objects
)

# Optional: Copy SDL3.dll if you ever switch back to shared SDL3
# add_custom_command(TARGET FactoryGame POST_BUILD
#     COMMAND ${CMAKE_COMMAND} -E copy_if_different
#     "${CMAKE_SOURCE_DIR}/lib/SDL3.dll"
#     $<TARGET_FILE_DIR:FactoryGame>
# )