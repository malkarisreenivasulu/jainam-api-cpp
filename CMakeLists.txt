cmake_minimum_required(VERSION 3.20)

project(
    JainamAPICpp
    VERSION 0.1.0
    DESCRIPTION "Jainam ProTrade API SDK for modern C++"
    LANGUAGES CXX
)

include(FetchContent)
include(GNUInstallDirs)

option(JAINAM_API_BUILD_TESTS "Build Jainam API C++ tests" ON)
option(JAINAM_API_BUILD_EXAMPLES "Build Jainam API C++ examples" ON)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(CPR_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(CPR_BUILD_TESTS_SSL OFF CACHE BOOL "" FORCE)
set(CPR_ENABLE_CURL_HTTP_ONLY ON CACHE BOOL "" FORCE)
set(CPR_CURL_USE_LIBPSL OFF CACHE BOOL "" FORCE)
set(USE_TLS ON CACHE BOOL "" FORCE)
set(USE_OPEN_SSL ON CACHE BOOL "" FORCE)
set(IXWEBSOCKET_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(IXWEBSOCKET_BUILD_TESTS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.12.0
    GIT_SHALLOW TRUE
)
FetchContent_Declare(
    cpr
    GIT_REPOSITORY https://github.com/libcpr/cpr.git
    GIT_TAG 1.14.2
    GIT_SHALLOW TRUE
)
FetchContent_Declare(
    ixwebsocket
    GIT_REPOSITORY https://github.com/machinezone/IXWebSocket.git
    GIT_TAG v12.0.1
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(nlohmann_json cpr ixwebsocket)

add_library(jainam_api
    src/auth.cpp
    src/client.cpp
    src/order.cpp
    src/websocket.cpp
)
add_library(JainamAPI::jainam_api ALIAS jainam_api)

target_compile_features(jainam_api PUBLIC cxx_std_20)
target_include_directories(jainam_api
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(jainam_api
    PUBLIC nlohmann_json::nlohmann_json
    PRIVATE cpr::cpr ixwebsocket
)

if(MSVC)
    target_compile_options(jainam_api PRIVATE /W4 /permissive-)
else()
    target_compile_options(jainam_api PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()

if(JAINAM_API_BUILD_EXAMPLES)
    add_executable(jainam_profile_example examples/profile.cpp)
    target_link_libraries(jainam_profile_example PRIVATE JainamAPI::jainam_api)

    add_executable(jainam_order_example examples/place_order.cpp)
    target_link_libraries(jainam_order_example PRIVATE JainamAPI::jainam_api)
endif()

if(JAINAM_API_BUILD_TESTS)
    include(CTest)
    add_executable(jainam_api_tests tests/test_jainam_api.cpp)
    target_link_libraries(jainam_api_tests PRIVATE JainamAPI::jainam_api)
    add_test(NAME jainam_api_tests COMMAND jainam_api_tests)
endif()

install(TARGETS jainam_api
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
