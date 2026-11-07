cmake_policy(SET CMP0048 NEW)
cmake_minimum_required(VERSION 3.25)
project(TAGBASE-LUA VERSION 0.1.0 LANGUAGES C)

message("Project Name set to ${PROJECT_NAME} ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}")

set(BUILD_SHARED_LIBS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type")
endif()

set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
    Debug
    Release
)
include(CTest)

option(BUILD_DOC "Build documentation." OFF)
option(BUILD_TESTING "Build the test suite" ON)


include(FindLua)
# message("Lua Libraries Found: ${LUA_LIBRARIES}")
include_directories(${LUA_INCLUDE_DIR})
if(NOT LUA_LIBRARIES)
  message(FATAL_ERROR "Lua library not found!!")
endif()

message("Lua Version ${LUA_VERSION_STRING} found")
# concatenate Lua major/minor versions together so we can do a comparison
set(LUA_VERSION_TEST "${LUA_VERSION_MAJOR}${LUA_VERSION_MINOR}")
if(${LUA_VERSION_TEST} LESS 53)
  message(FATAL_ERROR "Lua Version 5.3 or later required")
endif()


find_program(HAVE_ASCIIDOC_PDF NAMES asciidoctor-pdf)
find_program(HAVE_ASCIIDOC NAMES asciidoctor)
if(HAVE_ASCIIDOC_PDF)
    message("Found Asciidoctor PDF" ${HAVE_ASCIIDOC_PDF})
endif()
if(HAVE_ASCIIDOC)
    message("Found Asciidoctor" ${HAVE_ASCIIDOC_PDF})
endif()

if(CMAKE_BUILD_TYPE MATCHES Debug)
  message("Building Debug Symbols and Verbose Warnings")
  add_compile_options(-Wall -pedantic -O0 -DDEBUG)
endif()

# This is for the config.h file
include_directories(${PROJECT_BINARY_DIR}/src)
include_directories(src)
add_subdirectory(src)

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()

# if(BUILD_DOC)
#   message("Building Documentation")
#   add_subdirectory(doc)
# endif()
