cmake_minimum_required(VERSION 3.13.0)
project(dataRecorderOPRA CXX)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE "Release")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(DATA_RECORDER_BIN "dataRecorderOPRA")
set(CONTRACT_FILE_BIN "contract")
set(FILE_PARSER_BIN "fileParser")

find_package(Boost REQUIRED COMPONENTS system filesystem)
find_package(fmt REQUIRED)

add_definitions(-DBOOST_BIND_GLOBAL_PLACEHOLDERS)

if(CMAKE_COMPILER_IS_GNUCXX)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wno-strict-overflow -Wno-unknown-pragmas -frecord-gcc-switches")
endif()

set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -Wall -ggdb -O0 -g3 -Debug")

set(INCLUDES
  src/
  src/include/
  src/handler/
  src/processor/
  src/source/
  lib/
  "/home/vidit/libs/quill/header_file/"
  "/home/vidit/libs/cpp_includes/"
  "/home/vidit/libs/shm/"
  "/home/vidit/libs/two_nibbles/"
  "/home/vidit/libs/zstd/lib/"
)

set(APP_SOURCES
# test_parser.cpp
# test_multithreading.cpp
src/main.cpp
# temp/test_macro.cpp
# src/temp_2nibbles.cpp
# src/temp_zstd.cpp
# temp/temp_clock.cpp
)

set(COMMON_LIBS
  cfapi
  dbcapi64
  pkware64
  port64
  z
  pthread
  quill::quill
  fmt::fmt
  zstd
)

set(COMMON_LINK_DIRS
  /home/vidit/libs/us_infra/dbcapi
  /home/vidit/libs/us_infra/lib
  /home/vidit/libs/zstd/lib/

)

set(COMMON_RPATH_LINKS
  "LINKER:-rpath-link,/home/vidit/libs/us_infra/dbcapi"
  "LINKER:-rpath-link,/home/vidit/libs/us_infra/lib"
)

add_executable(${DATA_RECORDER_BIN} ${APP_SOURCES})
add_executable(${CONTRACT_FILE_BIN} ${APP_SOURCES})
add_executable(${FILE_PARSER_BIN} ${APP_SOURCES})

target_compile_options(${DATA_RECORDER_BIN} PRIVATE
  -DRECORD
)

target_compile_options(${CONTRACT_FILE_BIN} PRIVATE
  -DCONTRACT
)

target_compile_options(${FILE_PARSER_BIN} PRIVATE
  -DFILE_PARSER
)


add_subdirectory("/home/vidit/libs/quill" "${CMAKE_BINARY_DIR}/quill_build")

target_include_directories(${DATA_RECORDER_BIN} PUBLIC ${INCLUDES})
target_include_directories(${CONTRACT_FILE_BIN} PUBLIC ${INCLUDES})
target_include_directories(${FILE_PARSER_BIN} PUBLIC ${INCLUDES})

target_link_libraries(${DATA_RECORDER_BIN} PRIVATE ${COMMON_LIBS})
target_link_libraries(${CONTRACT_FILE_BIN} PRIVATE ${COMMON_LIBS})
target_link_libraries(${FILE_PARSER_BIN} PRIVATE ${COMMON_LIBS})

target_link_directories(${DATA_RECORDER_BIN} PRIVATE ${COMMON_LINK_DIRS})
target_link_directories(${CONTRACT_FILE_BIN} PRIVATE ${COMMON_LINK_DIRS})
target_link_directories(${FILE_PARSER_BIN} PRIVATE ${COMMON_LINK_DIRS})

target_link_options(${DATA_RECORDER_BIN} PRIVATE ${COMMON_RPATH_LINKS})
target_link_options(${CONTRACT_FILE_BIN} PRIVATE ${COMMON_RPATH_LINKS})
target_link_options(${FILE_PARSER_BIN} PRIVATE ${COMMON_RPATH_LINKS})