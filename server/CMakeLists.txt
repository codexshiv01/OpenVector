cmake_minimum_required(VERSION 3.10)
project(mta_server CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(BOOST_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/boost_1_86_0)
set(NANOPB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/nanopb)
set(TREZOR_CRYPTO_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/trezor-crypto)
set(GENERATED_DIR ${CMAKE_CURRENT_SOURCE_DIR}/generated)

file(GLOB TREZOR_CRYPTO_SOURCES
    ${TREZOR_CRYPTO_DIR}/*.c
    ${TREZOR_CRYPTO_DIR}/ed25519-donna/*.c
)
list(FILTER TREZOR_CRYPTO_SOURCES EXCLUDE REGEX ".*gui.*")

add_library(trezor_crypto STATIC ${TREZOR_CRYPTO_SOURCES})
target_include_directories(trezor_crypto PUBLIC ${TREZOR_CRYPTO_DIR})
target_compile_options(trezor_crypto PRIVATE -w)

target_compile_definitions(trezor_crypto PRIVATE RAND_PLATFORM_INDEPENDENT)

add_library(nanopb STATIC
    ${NANOPB_DIR}/pb_encode.c
    ${NANOPB_DIR}/pb_decode.c
    ${NANOPB_DIR}/pb_common.c
    ${GENERATED_DIR}/mta.pb.c
)
target_include_directories(nanopb PUBLIC ${NANOPB_DIR} ${GENERATED_DIR})

add_executable(mta_server
    src/main.cpp
    src/crypto_utils.cpp
    src/cot.cpp
    src/mta.cpp
    src/tcp_server.cpp
)

target_include_directories(mta_server PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${GENERATED_DIR}
    ${NANOPB_DIR}
    ${TREZOR_CRYPTO_DIR}
    ${BOOST_DIR}
)

target_link_libraries(mta_server PRIVATE
    trezor_crypto
    nanopb
    ws2_32
    mswsock
    bcrypt
)
