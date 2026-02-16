cmake_minimum_required(VERSION 3.31)
project(AiPet__)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SFML_DIR "C:/vcpkg/installed/x64-windows/include/SFML")

find_package(SFML 3.0 COMPONENTS Graphics Window System REQUIRED)
find_package(OpenGL REQUIRED)
find_package(CURL REQUIRED)

set(SOURCES
    src/main.cpp
    src/Pet.cpp
    src/ChatWindow.cpp
    src/AiManager.cpp)

set(HEADERS
    src/Pet.h
    src/ChatWindow.h
    src/AiManager.h)


add_executable(AiPet__ ${SOURCES} ${HEADERS})
target_link_libraries(AiPet__
        SFML::Graphics
        SFML::Window
        SFML::System
        OpenGL::GL
        CURL::libcurl
)

if(CURL_FOUND)
    target_link_libraries(AiPet__ ${CURL_LIBRARIES})
    target_include_directories(AiPet__ PRIVATE ${CURL_INCLUDE_DIRS})
endif()