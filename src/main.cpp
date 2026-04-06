#include <assert.h>
#include <cstdio>
#include <cmath>
#include <format>
#include <iostream>
#include <random>

#include <SDL3/SDL.h>
#include <glad/glad.h>
#include <stb_image.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_opengl3.h>

const char *vertShaderSource =
    "#version 330 core\n"
    "layout (location = 0) in vec2 aPos;\n"
    "layout (location = 1) in vec3 aColor;\n"
    "layout (location = 2) in vec2 aUV;\n"
    "out vec3 vertColor;\n"
    "out vec2 vertUV;\n"
    "uniform mat4 projection;\n"
    "void main()\n"
    "{\n"
    "   gl_Position = projection * vec4(aPos, 0.0, 1.0);\n"
    "   vertColor = aColor;\n"
    "   vertUV = aUV;\n"
    "}\n\0";

const char *fragShaderSource =
    "#version 330 core\n"
    "in vec3 vertColor;\n"
    "in vec2 vertUV;\n"
    "out vec4 FragColor;\n"
    "uniform vec3 objectColor;\n"
    "uniform sampler2D texture1;\n"
    "uniform sampler2D texture2;\n"
    "void main()\n"
    "{\n"
    "   vec3 texel1 = texture(texture1, vertUV).rgb;\n"
    "   vec3 texel2 = texture(texture2, vertUV).rgb;\n"
    "   FragColor = vec4(objectColor * vertColor * texel1 * texel2, 1.0);\n"
    "}\n\0";

const char *sceneShaderVertSource =
    "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "layout (location = 1) in vec4 aColor;\n"
    "layout (location = 2) in vec2 aUV;\n"
    "out vec4 vertColor;\n"
    "out vec2 vertUV;\n"
    "uniform mat4 projection;\n"
    "uniform mat4 viewModel;\n"
    "void main()\n"
    "{\n"
    "   gl_Position = projection * viewModel * vec4(aPos, 1.0);\n"
    "   vertColor = aColor;\n"
    "   vertUV = aUV;\n"
    "}\n\0";

const char *sceneShaderFragSource =
    "#version 330 core\n"
    "in vec4 vertColor;\n"
    "in vec2 vertUV;\n"
    "out vec4 FragColor;\n"
    "uniform vec4 objectColor;\n"
    "uniform sampler2D diffuseTex;\n"
    "void main()\n"
    "{\n"
    "   vec4 diffuseColor = texture(diffuseTex, vertUV);\n"
    "   FragColor = vertColor;\n"
    "}\n\0";

const char *screenShaderVertSource =
    "#version 330 core\n"
    "layout (location = 0) in vec2 aPos;\n"
    "layout (location = 1) in vec2 aTexCoords;\n"
    "uniform mat4 projection;\n"
    "out vec2 TexCoords;\n"
    "void main()\n"
    "{\n"
    "    gl_Position = projection * vec4(aPos.x, aPos.y, 0.0, 1.0);\n"
    "    TexCoords = aTexCoords;\n"
    "}\n\0";

const char *screenShaderFragSource =
    "#version 330 core\n"
    "out vec4 FragColor;\n"
    "in vec2 TexCoords;\n"
    "uniform sampler2D screenTexture;\n"
    "void main()\n"
    "{\n"
    "   FragColor = texture(screenTexture, TexCoords);\n"
    "}\n\0";

struct JitterValues
{
    float translateX;
    float translateY;
    float translateZ;
    float rotateX;
    float rotateY;
    float scaleX;
    float scaleY;
    float scaleZ;
};

GLuint compileShader(GLenum type, const char *source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);

    int success;
    char infoLog[512];
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(shader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }
    assert(success);
    return shader;
}

GLuint linkShaders(GLuint vertShader, GLuint fragShader)
{
    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertShader);
    glAttachShader(shaderProgram, fragShader);
    glLinkProgram(shaderProgram);
    
    int success;
    char infoLog[512];
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }
    return shaderProgram;
}

float getTime()
{
    uint64_t ticks = SDL_GetTicks();
    float time = (float)ticks * 0.001f;
    return time;
}

glm::uvec2 getWindowSize(SDL_Window* window)
{
    int w, h;
    SDL_GetWindowSize(window, &w, &h);
    return glm::uvec2{ static_cast<uint32_t>(w), static_cast<uint32_t>(h) };
}

std::default_random_engine gRndEngine;

float getRandomFloat()
{
    std::uniform_real_distribution<float> rndDist(0.0f, 1.0f);
    return rndDist(gRndEngine);
}

void generateJitterValues(JitterValues *values, int count)
{
    for (int i = 0; i < count; i++)
    {
        values[i].translateX;
        values[i].translateX = getRandomFloat() * 0.2f;
        values[i].translateY = getRandomFloat() * 0.2f;
        values[i].translateZ = getRandomFloat() * 0.2f;
        values[i].rotateX = getRandomFloat() * 40.0f - 20.0f;
        values[i].rotateY = getRandomFloat() * 40.0f - 20.0f;
        values[i].scaleX = getRandomFloat() * 0.5f;
        values[i].scaleY = getRandomFloat() * 0.5f;
        values[i].scaleZ = getRandomFloat() * 0.5f;
    }
}

int main(int argc, char **argb)
{
    bool result;

    result = SDL_Init(SDL_INIT_VIDEO);
    assert(result);

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);

    glm::vec2 fbSize{ 640.0f, 480.0f };
    float scale{ 2.0f };
    glm::uvec2 initialWindowSize{ static_cast<uint32_t>(fbSize.x * scale), static_cast<uint32_t>(fbSize.y * scale) };

    SDL_Window* window = SDL_CreateWindow("Cassava!!!", initialWindowSize.x, initialWindowSize.y, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    assert(window);
    glm::uvec2 windowSize = getWindowSize(window);

    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    result = gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress);
    assert(result);

    const char* vendor = reinterpret_cast<const char*>(glGetString(GL_VENDOR));
    const char* renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    const char* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    const char* glslVersion = reinterpret_cast<const char*>(glGetString(GL_SHADING_LANGUAGE_VERSION));

    std::cout << std::format("Vendor: {}\n", vendor);
    std::cout << std::format("Renderer: {}\n", renderer);
    std::cout << std::format("Version: {}\n", version);
    std::cout << std::format("GLSL Version: {}\n", glslVersion);

    gRndEngine.seed((unsigned)time(nullptr));

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io{ ImGui::GetIO() };
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    
    ImGui::StyleColorsDark();
    
    float main_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(main_scale);
    style.FontScaleDpi = main_scale;

    ImGui_ImplSDL3_InitForOpenGL(window, glContext);
    ImGui_ImplOpenGL3_Init("#version 330");

    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertShaderSource);
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragShaderSource);
    GLuint shader = linkShaders(vertexShader, fragmentShader);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    int objectColorUniformLocation = glGetUniformLocation(shader, "objectColor");
    int projectionUniformLocation = glGetUniformLocation(shader, "projection");

    vertexShader = compileShader(GL_VERTEX_SHADER, screenShaderVertSource);
    fragmentShader = compileShader(GL_FRAGMENT_SHADER, screenShaderFragSource);
    GLuint screenShader = linkShaders(vertexShader, fragmentShader);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    int screenProjectionUniformLocation = glGetUniformLocation(screenShader, "projection");

    vertexShader = compileShader(GL_VERTEX_SHADER, sceneShaderVertSource);
    fragmentShader = compileShader(GL_FRAGMENT_SHADER, sceneShaderFragSource);
    GLuint sceneShader = linkShaders(vertexShader, fragmentShader);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    int sceneObjectColorUniformLocation = glGetUniformLocation(sceneShader, "objectColor");
    int sceneProjectionUniformLocation = glGetUniformLocation(sceneShader, "projection");
    int sceneViewModelUniformLocation = glGetUniformLocation(sceneShader, "viewModel");

    // texture1
    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(true);
    uint8_t *data = stbi_load("assets/wall.jpg", &width, &height, &nrChannels, 0);
    assert(data);

    GLuint texture1;
    glGenTextures(1, &texture1);
    glBindTexture(GL_TEXTURE_2D, texture1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(data);
    data = nullptr;

    // texture2
    data = stbi_load("assets/container.jpg", &width, &height, &nrChannels, 0);
    assert(data);

    GLuint texture2;
    glGenTextures(1, &texture2);
    glBindTexture(GL_TEXTURE_2D, texture2);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(data);
    data = nullptr;

    float vertices[] = {
        200.0f, 100.0f,  1.0f, 0.0f, 0.0f,  1.0f, 1.0f, // top right
        200.0f, 200.0f,  0.0f, 1.0f, 0.0f,  1.0f, 0.0f, // bottom right
        100.0f, 200.0f,  0.0f, 0.0f, 1.0f,  0.0f, 0.0f, // bottom left
        100.0f, 100.0f,  1.0f, 1.0f, 1.0f,  0.0f, 1.0f, // top left
    };

    uint32_t indices[] = {
        0, 1, 3,
        1, 2, 3
    };

    GLuint VBO, VAO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    size_t stride = 7 * sizeof(float);
    // loc 0: vec2 position
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(0);
    // loc 1: vec3 color
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    // loc 2: vec2 uv
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(5 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindBuffer(GL_ARRAY_BUFFER, 0); 
    glBindVertexArray(0);

    glUseProgram(shader);
    glUniform1i(glGetUniformLocation(shader, "texture1"), 0);
    glUniform1i(glGetUniformLocation(shader, "texture2"), 1);

    glUseProgram(sceneShader);
    glUniform1i(glGetUniformLocation(sceneShader, "diffuseTex"), 0);

    float animationSpeed = 1.0f;

    // offscreen framebuffer
    unsigned int framebuffer;
    glGenFramebuffers(1, &framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);

    unsigned int textureColorbuffer;
    glGenTextures(1, &textureColorbuffer);
    glBindTexture(GL_TEXTURE_2D, textureColorbuffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, (uint32_t)fbSize.x, (uint32_t)fbSize.y, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textureColorbuffer, 0);  

    unsigned int rbo;
    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo); 
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, (uint32_t)fbSize.x, (uint32_t)fbSize.y);  
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);

    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        std::cout << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!" << std::endl;
    }

    bool recreateFb = false;
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    unsigned int quadVAO, quadVBO;
    glGenVertexArrays(1, &quadVAO);
    glGenBuffers(1, &quadVBO);
    glBindVertexArray(quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
    glBufferData(GL_ARRAY_BUFFER, 24 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));

    glBindBuffer(GL_ARRAY_BUFFER, 0); 
    glBindVertexArray(0);

    glm::vec3 letterBoxColor{ 0.0f, 0.0f, 0.0f };

    // 3D scene setup
#if 1
    float cubeVertices[] = {
        // Front face
        -0.5f, -0.5f,  0.5f,  1.0f, 0.0f, 0.0f, 1.0f,  0.0f, 0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, 1.0f, 0.0f, 1.0f,  1.0f, 0.0f,
         0.5f,  0.5f,  0.5f,  0.0f, 0.0f, 1.0f, 1.0f,  1.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f, 1.0f,  0.0f, 1.0f,

        // Back face
        -0.5f, -0.5f, -0.5f,  1.0f, 0.0f, 0.0f, 1.0f,  1.0f, 0.0f,
         0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 0.0f, 1.0f,  0.0f, 0.0f,
         0.5f,  0.5f, -0.5f,  0.0f, 0.0f, 1.0f, 1.0f,  0.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f, 1.0f,  1.0f, 1.0f,

        // Left face
        -0.5f, -0.5f, -0.5f,  1.0f, 0.0f, 0.0f, 1.0f,  0.0f, 0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, 1.0f, 0.0f, 1.0f,  1.0f, 0.0f,
        -0.5f,  0.5f,  0.5f,  0.0f, 0.0f, 1.0f, 1.0f,  1.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f, 1.0f,  0.0f, 1.0f,

        // Right face
         0.5f, -0.5f, -0.5f,  1.0f, 0.0f, 0.0f, 1.0f,  1.0f, 0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, 1.0f, 0.0f, 1.0f,  0.0f, 0.0f,
         0.5f,  0.5f,  0.5f,  0.0f, 0.0f, 1.0f, 1.0f,  0.0f, 1.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f, 1.0f,  1.0f, 1.0f,

        // Top face
        -0.5f,  0.5f, -0.5f,  1.0f, 0.0f, 0.0f, 1.0f,  0.0f, 1.0f,
         0.5f,  0.5f, -0.5f,  0.0f, 1.0f, 0.0f, 1.0f,  1.0f, 1.0f,
         0.5f,  0.5f,  0.5f,  0.0f, 0.0f, 1.0f, 1.0f,  1.0f, 0.0f,
        -0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f, 1.0f,  0.0f, 0.0f,

        // Bottom face
        -0.5f, -0.5f, -0.5f,  1.0f, 0.0f, 0.0f, 1.0f,  1.0f, 1.0f,
         0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 0.0f, 1.0f,  0.0f, 1.0f,
         0.5f, -0.5f,  0.5f,  0.0f, 0.0f, 1.0f, 1.0f,  0.0f, 0.0f,
        -0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 1.0f, 1.0f,  1.0f, 0.0f,
    };

    unsigned int cubeIndices[] = {
        0, 1, 2,  2, 3, 0,       // Front
        4, 5, 6,  6, 7, 4,       // Back
        8, 9,10, 10,11, 8,       // Left
        12,13,14, 14,15,12,       // Right
        16,17,18, 18,19,16,       // Top
        20,21,22, 22,23,20        // Bottom
    };

    GLuint sceneVBO, sceneVAO, sceneEBO;
    glGenVertexArrays(1, &sceneVAO);
    glGenBuffers(1, &sceneVBO);
    glGenBuffers(1, &sceneEBO);
    glBindVertexArray(sceneVAO);
    glBindBuffer(GL_ARRAY_BUFFER, sceneVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sceneEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(cubeIndices), cubeIndices, GL_STATIC_DRAW);

    stride = (3 + 4 + 2) * sizeof(float);
    // loc 0: vec3 position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(0);
    // loc 1: vec4 color
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    // loc 2: vec2 uv
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(7 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindBuffer(GL_ARRAY_BUFFER, 0); 
    glBindVertexArray(0);
#endif

    int frameI = 0;

    int cubeCols = 5;
    int cubeRows = 5;
    int cubeCount = cubeCols * cubeRows;
    JitterValues *jitterValues = new JitterValues[cubeCount];

    generateJitterValues(jitterValues, cubeCount);

    int jitterPeriod = 7;

    bool running = true;
    while (running)
    {
        for (SDL_Event e; SDL_PollEvent(&e);)
        {
            ImGui_ImplSDL3_ProcessEvent(&e);

            if (e.type == SDL_EVENT_QUIT)
            {
                running = false;
            }

            if (e.type == SDL_EVENT_WINDOW_RESIZED)
            {
                windowSize = getWindowSize(window);
            }
        }

        frameI++;

        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);

        if (recreateFb)
        {
            glDeleteTextures(1, &textureColorbuffer);
            glGenTextures(1, &textureColorbuffer);
            glBindTexture(GL_TEXTURE_2D, textureColorbuffer);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, (uint32_t)fbSize.x, (uint32_t)fbSize.y, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glBindTexture(GL_TEXTURE_2D, 0);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textureColorbuffer, 0);  

            glDeleteRenderbuffers(1, &rbo);
            glGenRenderbuffers(1, &rbo);
            glBindRenderbuffer(GL_RENDERBUFFER, rbo); 
            glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, (uint32_t)fbSize.x, (uint32_t)fbSize.y);  
            glBindRenderbuffer(GL_RENDERBUFFER, 0);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);

            if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            {
                std::cout << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!" << std::endl;
            }

            recreateFb = false;
        }

        glClearColor(0.0f, 0.07f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glViewport(0, 0, (uint32_t)fbSize.x, (uint32_t)fbSize.y);

        glUseProgram(shader);

        glm::mat4 projection = glm::ortho(0.0f, fbSize.x, fbSize.y, 0.0f, -1.0f, 1.0f);
        glUniformMatrix4fv(projectionUniformLocation, 1, GL_FALSE, glm::value_ptr(projection));

        glBindVertexArray(VAO);

        constexpr float PI = 3.141592653589793f;
        float time = getTime() * animationSpeed;
        float period = 2.0f * PI;
        float red = sin(time) * 0.5f + 0.5f;
        float green = sin(time + period / 3.0f) * 0.5f + 0.5f;
        float blue = sin(time + 2.0f * period / 3.0f) * 0.5f + 0.5f;
        glUniform3f(objectColorUniformLocation, red, green, blue);

        // bind slot 0 to texture1
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture1);
        // bind slot 1 to texture2
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, texture2);

        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // Draw 3D scene
        glUseProgram(sceneShader);

        glEnable(GL_DEPTH_TEST);

        glUniform4f(sceneObjectColorUniformLocation, 1.0f, 1.0f, 1.0f, 1.0f);

        projection = glm::perspective(glm::radians(45.0f), fbSize.x / fbSize.y, 0.1f, 100.0f);
        glUniformMatrix4fv(sceneProjectionUniformLocation, 1, GL_FALSE, glm::value_ptr(projection));

        glm::mat4 view = glm::mat4(1.0f);
        view = glm::translate(view, glm::vec3(0.0f, 0.0f, -3.0f));

        glBindVertexArray(sceneVAO);

        float distanceCovered = 2.0f;
        float spacing = distanceCovered / cubeCols;
        float startingCoord = -distanceCovered * 0.5f;

        if (frameI % jitterPeriod == 0)
        {
            generateJitterValues(jitterValues, cubeCount);
        }

        int cubeI = 0;
        for (int cubeCol = 0; cubeCol < cubeCols; cubeCol++)
        {
            for (int cubeRow = 0; cubeRow < cubeRows; cubeRow++)
            {
                glm::mat4 model = glm::mat4(1.0f);
                model = glm::translate(model, glm::vec3(startingCoord + cubeCol * spacing + jitterValues[cubeI].translateX, startingCoord + cubeRow * spacing + jitterValues[cubeI].translateY, 0.0f + jitterValues[cubeI].translateZ));
                model = glm::rotate(model, glm::radians(jitterValues[cubeI].rotateY), glm::vec3(0.0f, 1.0f, 0.0f));
                model = glm::rotate(model, glm::radians(-55.0f + jitterValues[cubeI].rotateX), glm::vec3(1.0f, 0.0f, 0.0f));
                model = glm::scale(model, glm::vec3{ 0.1f + jitterValues[cubeI].scaleX, 0.1f + jitterValues[cubeI].scaleY, 0.1f + jitterValues[cubeI].scaleZ});

                glm::mat4 viewModel = view * model;
                glUniformMatrix4fv(sceneViewModelUniformLocation, 1, GL_FALSE, glm::value_ptr(viewModel));

                glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

                cubeI++;
            }
        }

        glDisable(GL_DEPTH_TEST);

        // draw offscreen framebuffer to screen
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        glViewport(0, 0, windowSize.x, windowSize.y);

        glClearColor(letterBoxColor.r, letterBoxColor.g, letterBoxColor.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(screenShader);

        projection = glm::ortho(0.0f, static_cast<float>(windowSize.x), static_cast<float>(windowSize.y), 0.0f, -1.0f, 1.0f);
        glUniformMatrix4fv(screenProjectionUniformLocation, 1, GL_FALSE, glm::value_ptr(projection));

        glm::vec2 windowSizeF{ (float)windowSize.x, (float)windowSize.y };
        glm::vec2 screenQuadTopLeft{};
        glm::vec2 screenQuadBottomRight{};
        glm::vec2 fbActualSize{};

        float fbAspect = fbSize.x / fbSize.y;
        float windowAspect = windowSizeF.x / windowSizeF.y;

        if (fbAspect < windowAspect)
        {
            // letter box on the sides
            float quadHeight = windowSizeF.y;
            float scaleRatio = quadHeight / fbSize.y;
            float quadWidth = scaleRatio * fbSize.x;
            screenQuadTopLeft = { windowSizeF.x * 0.5f - quadWidth * 0.5f, 0.0f };
            screenQuadBottomRight = { screenQuadTopLeft.x + quadWidth, screenQuadTopLeft.y + quadHeight };
            fbActualSize = { quadWidth, quadHeight };
        }
        else
        {
            // letter box on top and bottom
            float quadWidth = windowSizeF.x;
            float scaleRatio = quadWidth / fbSize.x;
            float quadHeight = scaleRatio * fbSize.y;
            screenQuadTopLeft = { 0.0f, windowSizeF.y * 0.5f - quadHeight * 0.5f };
            screenQuadBottomRight = { screenQuadTopLeft.x + quadWidth, screenQuadTopLeft.y + quadHeight };
            fbActualSize = { quadWidth, quadHeight };
        }

        // screen quad VAO
        float currentScreenVerts[] = {
            screenQuadBottomRight.x, screenQuadTopLeft.y,  1.0f, 1.0f, // top right
            screenQuadBottomRight.x, screenQuadBottomRight.y,  1.0f, 0.0f, // bottom right
            screenQuadTopLeft.x, screenQuadBottomRight.y,  0.0f, 0.0f, // bottom left

            screenQuadBottomRight.x, screenQuadTopLeft.y,  1.0f, 1.0f, // top right
            screenQuadTopLeft.x, screenQuadBottomRight.y,  0.0f, 0.0f, // bottom left
            screenQuadTopLeft.x, screenQuadTopLeft.y,  0.0f, 1.0f, // top left
        };

        glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(currentScreenVerts), &currentScreenVerts);

        glBindVertexArray(quadVAO);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureColorbuffer);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        ImGui::ShowDemoWindow();

        ImGui::Begin("Config");
        ImGui::DragFloat("Animation speed", &animationSpeed, 0.01f, 0.1f, 10.0f);

        ImGui::SeparatorText("Window Size");
        ImGui::Text("Window Size: %.1f x %.1f", windowSizeF.x, windowSizeF.y);
        ImGui::Text("Scale: %.1f", fbActualSize.x / fbSize.x);
        ImGui::Text("Letterbox: %s", fbAspect < windowAspect ? "horizontal" : "vertical");
        if (ImGui::DragFloat2("FB Size", glm::value_ptr(fbSize)))
        {
            recreateFb = true;
        }

        ImGui::ColorEdit3("Letterbox Color", glm::value_ptr(letterBoxColor));

        ImGui::SeparatorText("Cubes");
        ImGui::DragInt("Jitter Period", &jitterPeriod, 1.0f, 1, 0);
        //jitterPeriod

        ImGui::End();

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        SDL_GL_SwapWindow(window);
    }

    glDeleteTextures(1, &texture1);
    glDeleteTextures(1, &texture2);
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shader);

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();

    SDL_GL_DestroyContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
