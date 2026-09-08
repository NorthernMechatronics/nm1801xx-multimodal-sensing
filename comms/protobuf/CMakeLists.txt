add_library(nm_protobuf STATIC)

set(NM_PROTOBUF_INCLUDES
    ${CMAKE_CURRENT_SOURCE_DIR}/nm-protobuf-codec-c/codec
    ${CMAKE_CURRENT_SOURCE_DIR}/nm-protobuf-codec-c/nanopb
    ${CMAKE_CURRENT_SOURCE_DIR}/pre-generated
    CACHE PATH "NM PROTOBUF includes"
)

target_include_directories(
    nm_protobuf
    PRIVATE
    ${NM_PROTOBUF_INCLUDES}
)

target_sources(
    nm_protobuf
    PRIVATE
    nm-protobuf-codec-c/codec/nm_pb_encode.c
    nm-protobuf-codec-c/codec/nm_pb_decode.c
    nm-protobuf-codec-c/codec/nm_codec.c
    nm-protobuf-codec-c/nanopb/pb_common.c
    nm-protobuf-codec-c/nanopb/pb_decode.c
    nm-protobuf-codec-c/nanopb/pb_encode.c
    pre-generated/nm_nanopb.pb.c
)
