// Implementação das bibliotecas de um arquivo só. Cada uma pode ser incluída
// com o seu #define em um único .cpp do projeto.
#define GLAD_GL_IMPLEMENTATION
#include <glad/gl.h>

#define CGLTF_IMPLEMENTATION
#include <cgltf.h>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include <stb_image.h>
