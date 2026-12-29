cmake_minimum_required(VERSION 3.20)
project(OpenClimb LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(PROTOBUF REQUIRED protobuf)
find_program(PROTOC_EXECUTABLE protoc REQUIRED)

file(GLOB HCR2_PROTO_FILES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/proto/*.proto")
set(HCR2_PROTO_GEN_DIR "${CMAKE_BINARY_DIR}/generated_protos")
file(MAKE_DIRECTORY "${HCR2_PROTO_GEN_DIR}")

set(HCR2_PROTO_SRCS)
set(HCR2_PROTO_HDRS)
foreach(PROTO_FILE ${HCR2_PROTO_FILES})
    get_filename_component(PROTO_NAME "${PROTO_FILE}" NAME_WE)
    set(GEN_CC "${HCR2_PROTO_GEN_DIR}/${PROTO_NAME}.pb.cc")
    set(GEN_H  "${HCR2_PROTO_GEN_DIR}/${PROTO_NAME}.pb.h")
    add_custom_command(
        OUTPUT "${GEN_CC}" "${GEN_H}"
        COMMAND "${PROTOC_EXECUTABLE}"
                "--proto_path=${CMAKE_SOURCE_DIR}/proto"
                "--cpp_out=${HCR2_PROTO_GEN_DIR}"
                "${PROTO_FILE}"
        DEPENDS ${HCR2_PROTO_FILES}
        COMMENT "Generating C++ protobuf for ${PROTO_NAME}.proto"
    )
    list(APPEND HCR2_PROTO_SRCS "${GEN_CC}")
    list(APPEND HCR2_PROTO_HDRS "${GEN_H}")
endforeach()

add_library(hcr2_protos STATIC ${HCR2_PROTO_SRCS} ${HCR2_PROTO_HDRS})
target_compile_options(hcr2_protos PRIVATE -O2)
target_include_directories(hcr2_protos PUBLIC "${HCR2_PROTO_GEN_DIR}" ${PROTOBUF_INCLUDE_DIRS})
target_link_directories(hcr2_protos PUBLIC ${PROTOBUF_LIBRARY_DIRS})
target_link_libraries(hcr2_protos PUBLIC ${PROTOBUF_LIBRARIES})

file(GLOB_RECURSE HCR2_BOX2D_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/third_party/box2d/Box2D/*.cpp")
add_library(hcr2_box2d STATIC ${HCR2_BOX2D_SOURCES})
target_compile_options(hcr2_box2d PRIVATE -O2)
target_include_directories(hcr2_box2d PUBLIC "${CMAKE_SOURCE_DIR}/third_party/box2d")

if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/cocos2d-x/cocos/cocos2d.h")
    include("${CMAKE_SOURCE_DIR}/cmake/cocos2d_x.cmake")
else()
    message(FATAL_ERROR "third_party/cocos2d-x not found. Clone Cocos2d-x v3 into third_party/cocos2d-x first (see README.md).")
endif()
