cmake_minimum_required(VERSION 3.22)
enable_language(C ASM)

set(hololink_Include_Dirs
${CMAKE_CURRENT_SOURCE_DIR}
)


# RTT
set(hololink_Src
    ${CMAKE_CURRENT_SOURCE_DIR}/hololink.c
    ${CMAKE_CURRENT_SOURCE_DIR}/crc32.c
)


# Create RTT static library
add_library(hololink OBJECT)
target_include_directories(stm32cubemx INTERFACE ${hololink_Include_Dirs})
target_sources(hololink PRIVATE ${hololink_Src})
target_link_libraries(hololink PUBLIC stm32cubemx)