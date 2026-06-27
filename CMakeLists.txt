cmake_minimum_required(VERSION 3.21)

project(WeatherStation VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Charts)

qt_add_executable(WeatherStation
    main.cpp
    include/DataManager.h
    include/MainWindow.h
    include/SensorSimulator.h
    include/WeatherData.h
    src/DataManager.cpp
    src/MainWindow.cpp
    src/SensorSimulator.cpp
    src/WeatherData.cpp
)

target_include_directories(WeatherStation PRIVATE include)

target_compile_definitions(WeatherStation PRIVATE
    WEATHERSTATION_DATA_DIR="${CMAKE_SOURCE_DIR}"
)

if(MINGW)
    target_compile_options(WeatherStation PRIVATE
        -finput-charset=UTF-8
        -fexec-charset=UTF-8
    )
endif()

target_link_libraries(WeatherStation PRIVATE
    Qt6::Widgets
    Qt6::Charts
)
