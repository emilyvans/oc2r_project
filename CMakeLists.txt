cmake_minimum_required(VERSION 4.0.1)

set (CMAKE_CXX_FLAGS "-Os -s")
set(RAPIDJSON_BUILD_EXAMPLES off)

project(test_poj)

add_executable(test ./vendor/cJSON/cJSON.c ./src/main.cpp ./src/Device.cpp ./src/Device_bus.cpp ./src/instrument.cpp ./src/emmidi.cpp)

add_subdirectory(vendor/rapidjson)

target_link_libraries(test PRIVATE RapidJSON)

target_include_directories(test PRIVATE vendor/cJSON/)
