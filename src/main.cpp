#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <vector>
#include <numeric>
#include <algorithm>
#include <cstdio>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

// Function declarations
void error_callback(int error, const char* description);
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow *window);
unsigned int create_shader_program(const char* vertex_path, const char* fragment_path);
bool extract_assets(const char* ref_path, const char* out_jar_mask_path, std::vector<float>& ember_palette);
unsigned int load_texture(const char* path);

const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

bool use_procedural_fallback = false;
static bool g_fullscreen = false;
static int g_windowed_width = SCR_WIDTH;
static int g_windowed_height = SCR_HEIGHT;
static int g_windowed_xpos = 100;
static int g_windowed_ypos = 100;
bool low_power_mode = false;

void error_callback(int error, const char* description) {
    fprintf(stderr, "GLFW Error: %s\n", description);
}

int main(int argc, char** argv) {
    glfwSetErrorCallback(error_callback);
    // GLFW: initialize and configure
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    bool start_windowed = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--windowed") {
            start_windowed = true;
        }
        if (std::string(argv[i]) == "--lowpower") {
            low_power_mode = true;
            std::cout << "Low power mode enabled." << std::endl;
        }
    }

    GLFWmonitor* primary = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = primary ? glfwGetVideoMode(primary) : NULL;

    if (mode) {
        glfwWindowHint(GLFW_RED_BITS, mode->redBits);
        glfwWindowHint(GLFW_GREEN_BITS, mode->greenBits);
        glfwWindowHint(GLFW_BLUE_BITS, mode->blueBits);
        glfwWindowHint(GLFW_REFRESH_RATE, mode->refreshRate);
    }

    GLFWwindow* window;
    if (start_windowed || !mode) {
        window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "LiveSmoke", NULL, NULL);
        g_fullscreen = false;
        if (!mode) {
            std::cout << "No primary monitor found. Starting in windowed mode." << std::endl;
        }
    } else {
        window = glfwCreateWindow(mode->width, mode->height, "LiveSmoke", primary, NULL);
        g_fullscreen = true;
    }

    if (window == NULL) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // GLAD: load all OpenGL function pointers
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // Asset Extraction
    std::vector<float> ember_palette;
    if (!extract_assets("assets/reference_full.jpg", "assets/jar_extracted.png", ember_palette)) {
        std::cout << "Asset extraction failed. Using procedural fallback." << std::endl;
        use_procedural_fallback = true;
    } else {
        std::cout << "Successfully extracted assets." << std::endl;
    }

    // Load Jar Texture
    unsigned int jar_texture = 0;
    if (!use_procedural_fallback) {
        jar_texture = load_texture("assets/jar_extracted.png");
        if (jar_texture == 0) {
            std::cerr << "Failed to load jar texture, falling back to procedural." << std::endl;
            use_procedural_fallback = true;
        }
    }

    // Build and compile our shader program
    unsigned int shaderProgram = create_shader_program("shaders/vert.glsl", "shaders/frag.glsl");
    if (shaderProgram == 0) {
        glfwTerminate();
        return -1;
    }

    unsigned int VAO;
    glGenVertexArrays(1, &VAO);

    // Render loop
    while (!glfwWindowShouldClose(window)) {
        processInput(window);

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);

        // Set uniforms
        glUniform1f(glGetUniformLocation(shaderProgram, "u_time"), (float)glfwGetTime());
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        glUniform2f(glGetUniformLocation(shaderProgram, "u_resolution"), (float)width, (float)height);
        glUniform1i(glGetUniformLocation(shaderProgram, "u_use_procedural_jar"), use_procedural_fallback);
        glUniform1i(glGetUniformLocation(shaderProgram, "u_lowpower"), low_power_mode);

        if (!use_procedural_fallback) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, jar_texture);
            glUniform1i(glGetUniformLocation(shaderProgram, "u_jar_tex"), 0);
        }

        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteProgram(shaderProgram);
    if (!use_procedural_fallback) glDeleteTextures(1, &jar_texture);
    glfwTerminate();
    return 0;
}

void toggle_fullscreen(GLFWwindow* window) {
    GLFWmonitor* primary = glfwGetPrimaryMonitor();
    if (!primary) {
        std::cout << "No primary monitor available for fullscreen toggle." << std::endl;
        return;
    }
    const GLFWvidmode* mode = glfwGetVideoMode(primary);
    g_fullscreen = !g_fullscreen;
    if (g_fullscreen) {
        glfwGetWindowPos(window, &g_windowed_xpos, &g_windowed_ypos);
        glfwGetWindowSize(window, &g_windowed_width, &g_windowed_height);
        glfwSetWindowMonitor(window, primary, 0, 0, mode->width, mode->height, mode->refreshRate);
    } else {
        glfwSetWindowMonitor(window, NULL, g_windowed_xpos, g_windowed_ypos, g_windowed_width, g_windowed_height, 0);
    }
}

void processInput(GLFWwindow *window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    static bool f11_pressed = false;
    if (glfwGetKey(window, GLFW_KEY_F11) == GLFW_PRESS) {
        if (!f11_pressed) {
            toggle_fullscreen(window);
            f11_pressed = true;
        }
    } else {
        f11_pressed = false;
    }
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

// Shader loading utility (same as before)
unsigned int create_shader_program(const char* vertex_path, const char* fragment_path) {
    std::string vertexCode;
    std::string fragmentCode;
    std::ifstream vShaderFile;
    std::ifstream fShaderFile;
    vShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    fShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    try {
        vShaderFile.open(vertex_path);
        fShaderFile.open(fragment_path);
        std::stringstream vShaderStream, fShaderStream;
        vShaderStream << vShaderFile.rdbuf();
        fShaderStream << fShaderFile.rdbuf();
        vShaderFile.close();
        fShaderFile.close();
        vertexCode = vShaderStream.str();
        fragmentCode = fShaderStream.str();
    } catch (std::ifstream::failure& e) {
        std::cerr << "ERROR::SHADER::FILE_NOT_SUCCESSFULLY_READ" << std::endl;
        return 0;
    }
    const char* vShaderCode = vertexCode.c_str();
    const char* fShaderCode = fragmentCode.c_str();
    unsigned int vertex, fragment;
    int success;
    char infoLog[512];
    vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vShaderCode, NULL);
    glCompileShader(vertex);
    glGetShaderiv(vertex, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertex, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
        return 0;
    }
    fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fShaderCode, NULL);
    glCompileShader(fragment);
    glGetShaderiv(fragment, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragment, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
        return 0;
    }
    unsigned int ID = glCreateProgram();
    glAttachShader(ID, vertex);
    glAttachShader(ID, fragment);
    glLinkProgram(ID);
    glGetProgramiv(ID, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(ID, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
        return 0;
    }
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    return ID;
}


// Asset extraction utility (same as before)
bool extract_assets(const char* ref_path, const char* out_jar_mask_path, std::vector<float>& ember_palette) {
    int width, height, channels;
    unsigned char *img = stbi_load(ref_path, &width, &height, &channels, 3);
    if (img == NULL) {
        std::cerr << "Failed to load reference image: " << ref_path << std::endl;
        return false;
    }

    int start_x = width / 2;
    int start_y = height / 2;
    int min_x = width, max_x = 0, min_y = height, max_y = 0;
    bool jar_found = false;

    for (int y = start_y; y < height; ++y) {
        for (int x = start_x; x < width; ++x) {
            unsigned char* p = img + (y * width + x) * 3;
            float r = p[0] / 255.0f; float g = p[1] / 255.0f; float b = p[2] / 255.0f;
            float brightness = (r + g + b) / 3.0f;
            if (brightness > 0.15f && brightness < 0.8f) {
                min_x = std::min(min_x, x); max_x = std::max(max_x, x);
                min_y = std::min(min_y, y); max_y = std::max(max_y, y);
                jar_found = true;
            }
        }
    }

    if (!jar_found) {
        std::cerr << "Could not locate the jar in the reference image." << std::endl;
        stbi_image_free(img);
        return false;
    }
    min_x = std::max(0, min_x-10); max_x = std::min(width-1, max_x+10);
    min_y = std::max(0, min_y-10); max_y = std::min(height-1, max_y+10);

    int mask_w = max_x - min_x;
    int mask_h = max_y - min_y;
    std::vector<unsigned char> mask_data(mask_w * mask_h * 2, 0); // 2 channels for luminance-alpha

    for (int y = 0; y < mask_h; ++y) {
        for (int x = 0; x < mask_w; ++x) {
            unsigned char* p = img + ((min_y + y) * width + (min_x + x)) * 3;
            float brightness = (p[0] + p[1] + p[2]) / (3.0f * 255.0f);
            unsigned char alpha = 0;
            if (brightness > 0.1) {
                 alpha = (unsigned char)(std::min(brightness * 2.5f, 1.0f) * 255);
            }
            mask_data[(y * mask_w + x) * 2 + 0] = 255; // White base
            mask_data[(y * mask_w + x) * 2 + 1] = alpha;
        }
    }

    if (!stbi_write_png(out_jar_mask_path, mask_w, mask_h, 2, mask_data.data(), mask_w * 2)) {
         std::cerr << "Failed to write jar mask PNG." << std::endl;
    }

    stbi_image_free(img);
    return true;
}

unsigned int load_texture(const char* path) {
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char *data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data) {
        GLenum format;
        if (nrComponents == 1) format = GL_RED;
        else if (nrComponents == 3) format = GL_RGB;
        else if (nrComponents == 4) format = GL_RGBA;
        else if (nrComponents == 2) format = GL_RG;


        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    } else {
        std::cout << "Texture failed to load at path: " << path << std::endl;
        stbi_image_free(data);
        return 0;
    }

    return textureID;
}
