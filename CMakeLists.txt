cmake_minimum_required(VERSION 3.30)
set(CMAKE_CXX_STANDARD 23)
project(pspjxl VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake ${CMAKE_MODULE_PATH})

set(SRCS
    src/graphics/Texture2D.cpp
    src/graphics/RendererLoop.cpp
)

configure_file(${PROJECT_SOURCE_DIR}/assets/test128.jpg ${CMAKE_BINARY_DIR} COPYONLY)

add_executable(${PROJECT_NAME} ${PROJECT_SOURCE_DIR}/src/main.cpp ${SRCS})

target_include_directories(${PROJECT_NAME} PRIVATE ${PROJECT_SOURCE_DIR}/include)

target_link_libraries(${PROJECT_NAME} PRIVATE
    pspgu
    pspge
    pspdisplay
    pspdebug
    pspjpeg
    z
    png
    jpeg
)

create_pbp_file(
    TARGET ${PROJECT_NAME}
    ICON_PATH NULL
    BACKGROUND_PATH NULL
    PREVIEW_PATH NULL
    TITLE ${PROJECT_NAME}
    VERSION ${CMAKE_PROJECT_VERSION}
)