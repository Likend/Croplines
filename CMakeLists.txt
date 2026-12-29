cmake_minimum_required(VERSION 3.27)
project(Croplines)

add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/source-charset:utf-8>")

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_COLOR_DIAGNOSTICS ON)

set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
    "Debug" "Release" "RelWithDebInfo" "MinSizeRel")
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Choose the build type" FORCE)
endif()

if(NOT DEFINED wxWidgets_USE_STATIC)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(wxWidgets_USE_STATIC OFF CACHE BOOL "Link wxWidgets statically")
    else()
        set(wxWidgets_USE_STATIC ON CACHE BOOL "Link wxWidgets statically")
    endif()
endif()

find_package(wxWidgets CONFIG REQUIRED COMPONENTS aui core base gl)
find_package(cereal REQUIRED)
find_package(TBB REQUIRED)
find_package(OpenGL REQUIRED)

if(CMAKE_BUILD_TYPE AND (CMAKE_BUILD_TYPE STREQUAL "Debug"))
    add_executable(Croplines MACOSX_BUNDLE)
else()
    add_executable(Croplines WIN32 MACOSX_BUNDLE)
endif()
target_compile_options(Croplines PRIVATE -fsized-deallocation)
target_include_directories(Croplines PRIVATE src include)
target_link_libraries(Croplines PRIVATE
    wxWidgets::wxWidgets
    cereal::cereal
    TBB::tbb
    OpenGL::GL
    stdc++exp # experimental symbols for the C++23
)
target_sources(Croplines PRIVATE
    src/core/CommandController.cpp
    src/core/Document.cpp
    src/core/ImageScaleController.cpp
    src/core/ImageScaleModel.cpp
    src/core/Page.cpp
    src/core/algorithm/Image.cpp
    src/ui/App.cpp
    src/ui/Canvas.cpp
    src/ui/ConfigPanel.cpp
    src/ui/MainFrame.cpp
    src/ui/MenuBar.cpp
    src/ui/StatusBar.cpp
    src/ui/ToolBar.cpp
    src/ui/components/SliderWithSpin.cpp
    src/utils/Compare.cpp
)
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/Resource.cmake")
target_resource(Croplines
    ICON "MAIN_ICON"
        ICON_PATH_WIN "assets/mainicon.ico"
        ICON_PATH_MAC "assets/mainicon.icns"
    NAME "IMG_PREV_PAGE"      PATH "assets/prevslide.png"
    NAME "IMG_NEXT_PAGE"      PATH "assets/nextslide.png"
    NAME "IMG_SAVE"           PATH "assets/save.png"
    NAME "IMG_LOAD"           PATH "assets/loadbasic.png"
    NAME "IMG_ZOOM_PAGE"      PATH "assets/zoompage.png"
    NAME "IMG_CROP_CURR_PAGE" PATH "assets/crop.png"
    NAME "IMG_CROP_ALL_PAGE"  PATH "assets/cropall.png"
)

set_target_properties(Croplines PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "Croplines"
    MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.likend.Croplines"
)

if(NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_custom_command(TARGET Croplines POST_BUILD
        COMMAND ${CMAKE_STRIP} "$<TARGET_FILE:Croplines>")
endif()

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/Install.cmake")
