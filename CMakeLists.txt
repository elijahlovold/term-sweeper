cmake_minimum_required(VERSION 3.15)
project(term-sweeper CXX)

set(TARGET_MAIN term-sweeper)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(NOTCURSES REQUIRED notcurses)

file(GLOB_RECURSE SRC_FILES src/*.cpp)
add_executable(${TARGET_MAIN} ${SRC_FILES})

target_include_directories(${TARGET_MAIN} PRIVATE "include")

# libraries
add_subdirectory(lib/plog)
target_link_libraries(${TARGET_MAIN} PRIVATE plog::plog)
add_subdirectory(lib/readerwriterqueue)
target_link_libraries(${TARGET_MAIN} PUBLIC readerwriterqueue)
add_subdirectory(lib/simpleini)
target_link_libraries(${TARGET_MAIN} PRIVATE SimpleIni::SimpleIni)
target_include_directories(${TARGET_MAIN} PRIVATE lib/asio/include)
target_include_directories(${TARGET_MAIN} PRIVATE ${NOTCURSES_INCLUDE_DIRS})
target_link_libraries(${TARGET_MAIN} PRIVATE ${NOTCURSES_LIBRARIES})

target_compile_options(${TARGET_MAIN} PRIVATE -Wall -Wextra -Werror)
