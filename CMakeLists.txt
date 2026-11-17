
cmake_minimum_required(VERSION 3.10)

project(BenchmarkApp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_BUILD_TYPE Debug)
add_compile_options(-g -O0)
set(CMAKE_BUILD_TYPE Release)

# Compiler optimization
add_compile_options($<$<CONFIG:Release>:-O3>)

# Intel QPL
find_package(QPL CONFIG REQUIRED)

# Project headers
include_directories(${PROJECT_SOURCE_DIR}/include)

# Shared source files (exclude files that define main())
file(GLOB_RECURSE SRC_FILES CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/src/*.cpp"
)

# Benchmark source files
file(GLOB BENCH_FILES CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/bench/*.cpp"
)

message(STATUS "Shared source files:")
foreach(file ${SRC_FILES})
    message(STATUS "  ${file}")
endforeach()

message(STATUS "Benchmark files:")
foreach(file ${BENCH_FILES})
    message(STATUS "  ${file}")
endforeach()

# Build one executable per benchmark
foreach(BENCH_FILE ${BENCH_FILES})

    get_filename_component(BENCH_NAME ${BENCH_FILE} NAME_WE)

    add_executable(${BENCH_NAME}_exec
        ${BENCH_FILE}
        ${SRC_FILES}
    )

    target_link_libraries(${BENCH_NAME}_exec
        PRIVATE QPL::qpl
    )

endforeach()
