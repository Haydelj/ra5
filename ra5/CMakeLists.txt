set(PROJECT_NAME ra5)

################################################################################
# Source groups
################################################################################
set(Header_Files
    "contact_sheet.hpp"
    "dng.hpp"
    "imconfig.h"
    "imgui.h"
    "imgui_impl_glfw.h"
    "imgui_impl_opengl3.h"
    "imgui_impl_opengl3_loader.h"
    "imgui_internal.h"
    "imstb_rectpack.h"
    "imstb_textedit.h"
    "imstb_truetype.h"
    "invert.hpp"
    "lodepng.h"
    "lut.hpp"
    "profile.hpp"
    "raw.hpp"
    "roll.hpp"
    "shader.hpp"
    "stb_image.h"
    "stdafx.hpp"
    "tiny_dng_loader.h"
    "tiny_dng_writer.h"
    "ui.hpp"
    "window.hpp"
)
source_group("Header Files" FILES ${Header_Files})

set(Source_Files
    "imgui.cpp"
    "imgui_draw.cpp"
    "imgui_impl_glfw.cpp"
    "imgui_impl_opengl3.cpp"
    "imgui_tables.cpp"
    "imgui_widgets.cpp"
    "lodepng.cpp"
    "main.cpp"
)
source_group("Source Files" FILES ${Source_Files})

set(ALL_FILES
    ${Header_Files}
    ${Source_Files}
)

################################################################################
# Target
################################################################################
add_executable(${PROJECT_NAME} ${ALL_FILES})

set_target_properties(${PROJECT_NAME} PROPERTIES
    CXX_STANDARD          17
    CXX_STANDARD_REQUIRED ON
    INTERPROCEDURAL_OPTIMIZATION_RELEASE ON
)
################################################################################
# Include directories
################################################################################
target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

################################################################################
# Compile definitions
################################################################################
target_compile_definitions(${PROJECT_NAME} PRIVATE
    $<$<CONFIG:Debug>:_DEBUG>
    $<$<CONFIG:Release>:NDEBUG>
    UNICODE
    _UNICODE
)

################################################################################
# Compile and link options
################################################################################
target_compile_options(${PROJECT_NAME} PRIVATE
    -Wall
    -Wextra
    $<$<CONFIG:Debug>:-g -O0>
    $<$<CONFIG:Release>:-O2>
)

################################################################################
# Dependencies
################################################################################
find_package(OpenGL REQUIRED)
find_package(glfw3  REQUIRED)
find_package(GLEW REQUIRED)


target_link_libraries(${PROJECT_NAME} PRIVATE
    OpenGL::GL
    glfw
    GLEW::GLEW
    libraw::libraw
)


# macOS needs the Cocoa/IOKit/CoreVideo frameworks that GLFW depends on
if(APPLE)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
endif()

