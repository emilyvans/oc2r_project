cmake_minimum_required(VERSION 4.0.1)

set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O3 -g" CACHE STRING "")
set(RAPIDJSON_HAS_STDSTRING on)

project(test_poj)

set(HAL_SOURCES 
	./vendor/cJSON/cJSON.c
    ./src/Device.cpp
    ./src/Device_bus.cpp
    ./src/instrument.cpp
    ./src/global.cpp
)

set(SOURCES
    ./src/main.cpp
    ./src/emmidi.cpp
)

#add_compile_definitions(ENABLE_PROFILING)

add_executable(test ${SOURCES} ${HAL_SOURCES})
add_executable(fimex ./src/main_fimex.cpp ${HAL_SOURCES})


#foreach(source_file ${SOURCES})
#    set_source_files_properties(${source_file} PROPERTIES COMPILE_FLAGS "-finstrument-functions")
#endforeach()

#target_compile_options(test PRIVATE -finstrument-functions)
#add_compile_definitions(_GLIBCXX_USE_CXX11_ABI=0)

#add_subdirectory(vendor/rapidjson)

#target_link_libraries(test PRIVATE RapidJSON)

target_include_directories(test PRIVATE vendor/rapidjson/include)
target_include_directories(test PRIVATE vendor/cJSON/)
target_include_directories(fimex PRIVATE vendor/rapidjson/include)
target_include_directories(fimex PRIVATE vendor/cJSON/)
