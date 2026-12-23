cmake_minimum_required(VERSION 3.10)

project(BenchmarkApp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_BUILD_TYPE Release)
add_compile_options($<$<CONFIG:Release>:-O3>)

# Intel QPL
find_package(QPL CONFIG REQUIRED)

# Intel PQoS
find_library(PQOS_LIBRARY
    NAMES pqos
    PATHS
        /home/arash/qpl-install/lib
        /home/arash/qpl-install/lib64
    REQUIRED
)

message(STATUS "PQoS library: ${PQOS_LIBRARY}")

include_directories(${PROJECT_SOURCE_DIR}/include)

file(GLOB_RECURSE SRC_FILES CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/src/*.cpp"
)

file(GLOB BENCH_FILES CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/bench/*.cpp"
)

foreach(BENCH_FILE ${BENCH_FILES})

    get_filename_component(BENCH_NAME ${BENCH_FILE} NAME_WE)

    add_executable(${BENCH_NAME}_exec
        ${BENCH_FILE}
        ${SRC_FILES}
    )

    target_link_libraries(${BENCH_NAME}_exec
        PRIVATE
            QPL::qpl
            ${PQOS_LIBRARY}
    )
    target_compile_options(crc_bench_exec PRIVATE -msse4.2)

endforeach()