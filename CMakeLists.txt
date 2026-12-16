# The SDL3 port: the game's portable C (src/common) with an SDL3 platform
# layer (src/sdl3).  The DOS build is tools/build_dos.sh, not this.
#
#   cmake -B build/sdl3 -G Ninja && cmake --build build/sdl3
#   build/sdl3/neuromancer path/to/game        (the folder with NEURO1.DAT)
#
# The game's data (its tables, text and variables, as the DOS program has
# them) comes from your own copy: the unpacked load image that
# tools/extract_dos.sh writes (work/dos/neuro_image.bin), or NEURO_IMAGE.
# It is built into the executable, which is therefore for your own use.

cmake_minimum_required(VERSION 3.20)
project(neuromancer C ASM)

find_package(SDL3 REQUIRED CONFIG)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(NEURO_IMAGE "${CMAKE_SOURCE_DIR}/work/dos/neuro_image.bin" CACHE FILEPATH
    "the DOS load image, from tools/extract_dos.sh")
if(NOT EXISTS "${NEURO_IMAGE}")
    message(FATAL_ERROR "${NEURO_IMAGE} not found: run tools/extract_dos.sh "
                        "(needs your NEURO.EXE in orig/dos) or set NEURO_IMAGE")
endif()

set(gen "${CMAKE_BINARY_DIR}/gen")
add_custom_command(
    OUTPUT "${gen}/dos_syms.S" "${gen}/dos_image.bin"
    COMMAND Python3::Interpreter "${CMAKE_SOURCE_DIR}/tools/scripts/gen_port_data.py"
            "${CMAKE_SOURCE_DIR}/src/layout.json" "${CMAKE_SOURCE_DIR}/src/dos/symbols.txt"
            "${NEURO_IMAGE}" "${gen}"
    DEPENDS "${CMAKE_SOURCE_DIR}/tools/scripts/gen_port_data.py"
            "${CMAKE_SOURCE_DIR}/src/layout.json" "${CMAKE_SOURCE_DIR}/src/dos/symbols.txt"
            "${NEURO_IMAGE}"
    COMMENT "Generating the game's data from ${NEURO_IMAGE}")
set_source_files_properties("${gen}/dos_syms.S" PROPERTIES
    OBJECT_DEPENDS "${gen}/dos_image.bin"
    INCLUDE_DIRECTORIES "${gen}")

file(GLOB common_sources CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/common/*.c")
file(GLOB port_sources CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/sdl3/*.c")

add_executable(neuromancer ${common_sources} ${port_sources} "${gen}/dos_syms.S")
target_include_directories(neuromancer PRIVATE src/common src/sdl3)
target_link_libraries(neuromancer PRIVATE SDL3::SDL3)
# The game's C is C89 as MSC 5.0 took it (K&R declarations, return without
# a value); the port's own C is C99 (SDL3 needs it).
set_target_properties(neuromancer PROPERTIES C_STANDARD 99 C_EXTENSIONS ON)
set_source_files_properties(${common_sources} PROPERTIES COMPILE_OPTIONS "-std=gnu89")
# The game's names are its own (and provisional): hidden, so that no shared
# library can bind to one that shares a C library function's name.
set_target_properties(neuromancer PROPERTIES C_VISIBILITY_PRESET hidden)
# The game assumes DOS's signed char, reads its data through any pointer
# type, and redeclares C library functions as MSC 5.0 allowed.
target_compile_options(neuromancer PRIVATE
    $<$<COMPILE_LANGUAGE:C>:-fsigned-char -fno-strict-aliasing
    -Wno-builtin-declaration-mismatch>)
