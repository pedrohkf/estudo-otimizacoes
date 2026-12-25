cmake_minimum_required(VERSION 3.20)
project(impostor_demo LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Sem isso o CMake compila sem otimização, e qualquer medida de FPS perde o sentido.
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

include(FetchContent)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

# GLFW: janela, teclado e mouse. GLM: vetores e matrizes.
FetchContent_Declare(glfw GIT_REPOSITORY https://github.com/glfw/glfw.git GIT_TAG 3.4 GIT_SHALLOW ON)
FetchContent_Declare(glm GIT_REPOSITORY https://github.com/g-truc/glm.git GIT_TAG 1.0.1 GIT_SHALLOW ON)
FetchContent_Declare(imgui GIT_REPOSITORY https://github.com/ocornut/imgui.git GIT_TAG v1.93.1 GIT_SHALLOW ON)

# Jolt: física. Sem AVX, para rodar também em processador antigo.
foreach(opcao USE_AVX USE_AVX2 USE_AVX512 USE_LZCNT USE_TZCNT USE_F16C USE_FMADD INTERPROCEDURAL_OPTIMIZATION
        ENABLE_ALL_WARNINGS GENERATE_DEBUG_SYMBOLS OVERRIDE_CXX_FLAGS ENABLE_INSTALL
        DEBUG_RENDERER_IN_DEBUG_AND_RELEASE PROFILER_IN_DEBUG_AND_RELEASE
        TARGET_UNIT_TESTS TARGET_HELLO_WORLD TARGET_PERFORMANCE_TEST TARGET_SAMPLES TARGET_VIEWER)
  set(${opcao} OFF CACHE BOOL "" FORCE)
endforeach()
FetchContent_Declare(jolt GIT_REPOSITORY https://github.com/jrouwe/JoltPhysics.git GIT_TAG v5.7.0 GIT_SHALLOW ON SOURCE_SUBDIR Build)
FetchContent_MakeAvailable(glfw glm imgui jolt)

# A Dear ImGui não traz CMake, então montamos a biblioteca aqui.
add_library(imgui STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(imgui SYSTEM PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC glfw ${CMAKE_DL_LIBS})

add_executable(impostor_demo src/main.cpp src/fisica.cpp src/bibliotecas.cpp terceiros/bc7enc.cpp)
set_source_files_properties(terceiros/bc7enc.cpp PROPERTIES COMPILE_OPTIONS -w)
find_package(Threads REQUIRED)
target_link_libraries(impostor_demo PRIVATE glfw glm::glm imgui Jolt Threads::Threads)
# O GLFW já traz o glad, que carrega as funções do OpenGL.
target_include_directories(impostor_demo SYSTEM PRIVATE ${glfw_SOURCE_DIR}/deps terceiros)
target_compile_definitions(impostor_demo PRIVATE PASTA_SHADERS="${CMAKE_SOURCE_DIR}/shaders"
  PASTA_MODELOS="${CMAKE_SOURCE_DIR}/modelos"
  MODELO_PADRAO="${CMAKE_SOURCE_DIR}/modelos/cadeira/CUSIOSITY_CHAIR.glb")
target_compile_options(impostor_demo PRIVATE -Wall -Wextra)
