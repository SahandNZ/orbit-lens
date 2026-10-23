include(FetchContent)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
function(fetch_release name repo tag hash)
  set(url "https://codeload.github.com/${repo}/tar.gz/refs/tags/${tag}")
  if(EXISTS "${CMAKE_BINARY_DIR}/downloads/${tag}.tar.gz")
    set(url "${CMAKE_BINARY_DIR}/downloads/${tag}.tar.gz")
  endif()
  FetchContent_Declare(${name} URL "${url}" URL_HASH SHA256=${hash} ${ARGN})
  FetchContent_MakeAvailable(${name})
  set(${name}_SOURCE_DIR "${${name}_SOURCE_DIR}" PARENT_SCOPE)
endfunction()

set(GLFW_BUILD_DOCS OFF)
set(GLFW_BUILD_TESTS OFF)
set(GLFW_BUILD_EXAMPLES OFF)
set(GLFW_INSTALL OFF)
set(GLM_BUILD_TESTS OFF)
set(GLM_BUILD_LIBRARY OFF)
fetch_release(glfw glfw/glfw 3.4 c038d34200234d071fae9345bc455e4a8f2f544ab60150765d7704e08f3dac01)
fetch_release(glm g-truc/glm 1.0.1 9f3174561fd26904b23f0db5e560971cbf9b3cbda0b280f04d5c379d03bf234c)
fetch_release(glad Dav1dde/glad v2.0.8 44f06f9195427c7017f5028d0894f57eb216b0a8f7c4eda7ce883732aeb2d0fc SOURCE_SUBDIR cmake)
fetch_release(imgui ocornut/imgui v1.91.9b 8e1bbc76c71d74fef2fb85db7e7ca8eba13d6a86623c54992b60162db554ffdb)
if(BUILD_TESTING)
  set(INSTALL_GTEST OFF)
  set(BUILD_GMOCK OFF)
  set(gtest_force_shared_crt ON CACHE BOOL "")
  fetch_release(googletest google/googletest v1.16.0 78c676fc63881529bf97bf9d45948d905a66833fbfa5318ea2cd7478cb98f399)
endif()

glad_add_library(glad_gl STATIC REPRODUCIBLE API gl:core=4.1 EXTENSIONS NONE)
add_library(imgui STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PRIVATE glfw ${CMAKE_DL_LIBS})
target_compile_definitions(imgui PRIVATE GLFW_INCLUDE_NONE)
