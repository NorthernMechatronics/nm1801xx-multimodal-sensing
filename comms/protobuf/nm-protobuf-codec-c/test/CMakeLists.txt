cmake_minimum_required(VERSION 3.14.0)
project(NANOPB_TEST_HARNESS C)

set(CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/../nanopb/extra)
find_package(Nanopb REQUIRED)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -g -O0")

add_executable(test)

add_custom_target(nm_nanopb
    DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/nm_nanopb.proto"
)

add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/nm_nanopb.proto
    COMMAND sed -e [['/^#ifdef\|#endif/d']] nm.proto > ${CMAKE_CURRENT_BINARY_DIR}/nm_nanopb.proto
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/../nm-protobuf-definition/
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../nm-protobuf-definition/nm.proto
)

nanopb_generate_cpp(TARGET nm_pb_codec ${CMAKE_CURRENT_BINARY_DIR}/nm_nanopb.proto)
add_dependencies(nm_pb_codec nm_nanopb)

target_include_directories(
    test
    PRIVATE
    ../codec
    ../nanopb
)

target_sources(
    test
    PUBLIC
    test.c
    test_utils.c
    test_payload.c
    test_codec.c
    ../codec/nm_pb_encode.c
    ../codec/nm_pb_decode.c
    ../codec/nm_codec.c
)

target_link_libraries(test nm_pb_codec)