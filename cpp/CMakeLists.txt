# Add this to your existing tdoku CMakeLists.txt,
# or use it as a standalone CMakeLists.txt in your jni/ folder.

cmake_minimum_required(VERSION 3.14)
project(sudoku_generator_jni)

set(CMAKE_CXX_STANDARD 17)

# ── Find JNI (needed for jni.h) ──────────────────────────────────────────────
find_package(JNI REQUIRED)

# ── Tdoku sources (adjust paths to match your layout) ────────────────────────
set(TDOKU_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")   # root of the tdoku repo

# ── Shared library: libsudoku_generator.so ───────────────────────────────────
add_library(sudoku_generator SHARED
    sudoku_generator.cpp      # the C++ Generator + C API
    SudokuGeneratorJni.cpp    # the JNI layer
)

target_include_directories(sudoku_generator PRIVATE
    ${TDOKU_ROOT}/include     # for tdoku.h
    ${TDOKU_ROOT}/src         # for util.h
    ${JNI_INCLUDE_DIRS}       # for jni.h / jni_md.h
)

# Link against the tdoku solver (built as part of the main project)
target_link_libraries(sudoku_generator PRIVATE
    tdoku_solver              # the tdoku static/shared lib target
)

# Output: libsudoku_generator.so
# Copy to a location on your java.library.path, e.g. /usr/local/lib or
# src/main/resources/native/ and load explicitly in Spring Boot.