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

find_package(Threads REQUIRED)

# Bibliotecas de poucos arquivos, sem os nossos avisos do compilador.
add_library(terceiros STATIC terceiros/implementacoes.cpp terceiros/bc7enc.cpp)
# O GLFW já traz o glad, que carrega as funções do OpenGL.
target_include_directories(terceiros SYSTEM PUBLIC ${glfw_SOURCE_DIR}/deps terceiros)
target_compile_options(terceiros PRIVATE -w)

# Tudo menos o main, para os testes usarem o mesmo código do programa.
add_library(nucleo STATIC
  src/app/aplicacao.cpp
  src/app/entrada.cpp
  src/app/janela.cpp
  src/app/opcoes.cpp
  src/app/sessao.cpp
  src/graficos/alvo_fora_da_tela.cpp
  src/graficos/buffer_instancias.cpp
  src/graficos/geometria_modelo.cpp
  src/graficos/leitor_glb.cpp
  src/graficos/malha_simples.cpp
  src/graficos/medidor_gpu.cpp
  src/graficos/modelo.cpp
  src/graficos/programa.cpp
  src/graficos/suavizacao.cpp
  src/graficos/texturas_modelo.cpp
  src/impostor/arquivo_atlas.cpp
  src/impostor/atlas.cpp
  src/impostor/compressao.cpp
  src/impostor/fotografo.cpp
  src/interface/contexto_imgui.cpp
  src/interface/janela_atlas.cpp
  src/interface/painel.cpp
  src/jogo/fisica.cpp
  src/jogo/jogador.cpp
  src/jogo/obstaculos.cpp
  src/medicao/benchmarks.cpp
  src/mundo/cena.cpp
  src/mundo/cenarios.cpp
  src/mundo/especie.cpp
  src/mundo/terreno.cpp
  src/renderizacao/ajustes.cpp
  src/renderizacao/renderizador.cpp
  src/visibilidade/selecao.cpp)
target_include_directories(nucleo PUBLIC src)
target_link_libraries(nucleo PUBLIC terceiros glfw glm::glm imgui Jolt Threads::Threads)
target_compile_definitions(nucleo PRIVATE
  PASTA_SHADERS="${CMAKE_SOURCE_DIR}/shaders"
  PASTA_MODELOS="${CMAKE_SOURCE_DIR}/modelos"
  MODELO_PADRAO="${CMAKE_SOURCE_DIR}/modelos/cadeira/CUSIOSITY_CHAIR.glb")
target_compile_options(nucleo PRIVATE -Wall -Wextra -Wshadow)

add_executable(impostor_demo src/main.cpp)
target_link_libraries(impostor_demo PRIVATE nucleo)
target_compile_options(impostor_demo PRIVATE -Wall -Wextra -Wshadow)

# Rodar com: ctest --test-dir build --output-on-failure
enable_testing()
foreach(teste fisica visibilidade)
  add_executable(teste_${teste} testes/teste_${teste}.cpp)
  target_link_libraries(teste_${teste} PRIVATE nucleo)
  target_compile_options(teste_${teste} PRIVATE -Wall -Wextra -Wshadow)
  add_test(NAME ${teste} COMMAND teste_${teste})
endforeach()
