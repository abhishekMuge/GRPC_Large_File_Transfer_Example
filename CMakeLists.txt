cmake_minimum_required(VERSION 3.15)
project(CppGRPCExample LANGUAGES CXX)

# Set C++17 for modern gRPC features
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 1. Point CMake to your MSYS2 gRPC installation
# This helps find_package locate the .cmake files in C:\msys64\mingw64\lib\cmake
list(APPEND CMAKE_PREFIX_PATH "C:/msys64/mingw64")

find_package(gRPC CONFIG REQUIRED)
find_package(Protobuf CONFIG REQUIRED)

# 2. Define your specific Plugin path
set(GRPC_CPP_PLUGIN "C:/msys64/mingw64/bin/grpc_cpp_plugin.exe")

# 3. Setup paths for generated files
set(PROTO_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/proto")
set(PROTO_OUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(MAKE_DIRECTORY ${PROTO_OUT_DIR})

# 4. Run the Generator (protoc)
# This command creates: messenger.pb.h/cc AND messenger.grpc.pb.h/cc
add_custom_command(
    OUTPUT "${PROTO_OUT_DIR}/file_transfer.pb.cc" 
           "${PROTO_OUT_DIR}/file_transfer.pb.h"
           "${PROTO_OUT_DIR}/file_transfer.grpc.pb.cc"
           "${PROTO_OUT_DIR}/file_transfer.grpc.pb.h"
    COMMAND protobuf::protoc
    ARGS --cpp_out=${PROTO_OUT_DIR} 
         --grpc_out=${PROTO_OUT_DIR}
         --plugin=protoc-gen-grpc=${GRPC_CPP_PLUGIN}
         -I "${PROTO_SRC_DIR}"
         "${PROTO_SRC_DIR}/file_transfer.proto"
    DEPENDS "${PROTO_SRC_DIR}/file_transfer.proto"
)

# 5. Create the library from generated files
add_library(proto_lib 
    "${PROTO_OUT_DIR}/file_transfer.pb.cc" 
    "${PROTO_OUT_DIR}/file_transfer.grpc.pb.cc"
)

# Make sure the compiler can find the generated .h files
target_include_directories(proto_lib PUBLIC ${PROTO_OUT_DIR})
target_link_libraries(proto_lib PUBLIC gRPC::grpc++ protobuf::libprotobuf)

# 6. Build the Server and Client
add_executable(grpc_server src/server.cpp)
target_link_libraries(grpc_server PRIVATE proto_lib)

add_executable(grpc_client src/client.cpp)
target_link_libraries(grpc_client PRIVATE proto_lib)