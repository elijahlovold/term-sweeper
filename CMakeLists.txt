cmake_minimum_required(VERSION 3.15)
project(vim-sweeper CXX)

set(TARGET_CLIENT vim-sweeper)
set(TARGET_SERVER vim-sweeper-server)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(NOTCURSES REQUIRED notcurses)

add_executable(${TARGET_CLIENT}
    src/board.cpp
    src/chunk.cpp
    src/iface.cpp
    src/client_controller.cpp
    src/client_main.cpp
)
add_executable(${TARGET_SERVER}
    src/board.cpp
    src/chunk.cpp
    src/iface.cpp
    src/server_controller.cpp
    src/server_main.cpp
)

target_include_directories(${TARGET_CLIENT} PRIVATE src)
target_include_directories(${TARGET_SERVER} PRIVATE src)

# libraries
add_subdirectory(lib/plog)
target_link_libraries(${TARGET_CLIENT} PRIVATE plog::plog)
target_link_libraries(${TARGET_SERVER} PRIVATE plog::plog)
add_subdirectory(lib/readerwriterqueue)
target_link_libraries(${TARGET_CLIENT} PUBLIC readerwriterqueue)
target_link_libraries(${TARGET_SERVER} PUBLIC readerwriterqueue)

add_subdirectory(lib/simpleini)
target_link_libraries(${TARGET_CLIENT} PRIVATE SimpleIni::SimpleIni)
target_link_libraries(${TARGET_SERVER} PRIVATE SimpleIni::SimpleIni)

target_include_directories(${TARGET_CLIENT} PRIVATE lib/asio/include)
target_include_directories(${TARGET_SERVER} PRIVATE lib/asio/include)

target_include_directories(${TARGET_CLIENT} PRIVATE ${NOTCURSES_INCLUDE_DIRS})
target_link_libraries(${TARGET_CLIENT} PRIVATE
    ${NOTCURSES_LIBRARIES}
    notcurses++
)

target_link_libraries(${TARGET_CLIENT} PRIVATE xxhash)

set(LMDB_DIR ${CMAKE_SOURCE_DIR}/lib/lmdb/libraries/liblmdb)
set(LMDBXX_DIR ${CMAKE_SOURCE_DIR}/lib/lmdbxx)
add_library(lmdb STATIC IMPORTED)
set_target_properties(lmdb PROPERTIES
    IMPORTED_LOCATION ${LMDB_DIR}/liblmdb.a
    INTERFACE_INCLUDE_DIRECTORIES ${LMDB_DIR}
)
target_include_directories(${TARGET_CLIENT} PRIVATE ${LMDBXX_DIR})
target_include_directories(${TARGET_SERVER} PRIVATE ${LMDBXX_DIR})
target_link_libraries(${TARGET_CLIENT} PRIVATE lmdb)
target_link_libraries(${TARGET_SERVER} PRIVATE lmdb)

# target_compile_options(${TARGET_CLIENT} PRIVATE -Wall -Wextra -Werror)
