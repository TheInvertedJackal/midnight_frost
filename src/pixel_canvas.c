#include "pixel_canvas.h"
#define _USE_MATH_DEFINES
#include <math.h>
#include <stdlib.h>
#include "stb_image.h"
#include "img_loader.h"
#include "shader_srcs.h"

// Public Consts

    const float verts[] = {
        -1.0f, 1.0f,
        -1.0f, -1.0f,
        1.0f, -1.0f,
        1.0f, 1.0f,
    };

    const unsigned int indices[] = {0,1,2 ,0,2,3};

    const float blitVerts[] = {
    /*  x       y      u     v  */
        -1.0f,  1.0f,  0.0f, 1.0f,
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f
    };

// Structs

/*
 * Transform Struct: Used to transform images and pixel painting areas 
 * tx, ty: Transfrom in x and y, based on GPU calculated screen space
 * sx, sy: Scale x and y, based on GPU calculated screen space
 * rot: The rotation in Radians, rotates around the origin of the Quad
 */
typedef struct {
    float tx, ty;
    float sx, sy;
    float rot;
} Transform;

void _apply_transform_scale_px(Transform* t, int dW, int dH, int winH){
    t->sx = dW * 1.0 / winH;
    t->sy = dH * 1.0 / winH;
}

float _get_one_t_pos(int d, int size, float win_size){
    return (d * 1.0f / win_size * 2) + (size * 1.0f / win_size);
}

void _apply_transform_pos_px(Transform* t, int dX, int dY, int sizeX, int sizeY, int winW, int winH){
    t->tx = -1 + _get_one_t_pos(dX + ((winH - winW) / 2.0f), sizeX, winW * (winH * 1.0f / winW));
    t->ty = 1 - _get_one_t_pos(dY, sizeY, winH * 1.0f);
}


// Error Functions

int _p_mac_pixel_canvas_error_code = 0;
char* _p_mac_pixel_canvas_error_text = 0;

int GetPixelCanvasErrorCode(){
    return _p_mac_pixel_canvas_error_code;
}

const char* GetPixelCanvasErrorMessage(){
    return (const char*) _p_mac_pixel_canvas_error_text;
}

// Private Functions - Not Ment for Public Access

float _bound_float(float upper, float value, float lower){
    if (value > upper) return upper;
    if (value < lower) return lower;
    return value;
}

void _error(int error_code, const char* msg){
    _p_mac_pixel_canvas_error_code = error_code;
    _p_mac_pixel_canvas_error_text = msg;
}

// Check to determine if the canvas is running or has a valid pointer
int _canvas_operational(PixelCanvas* canvas){
    if(canvas == 0){ // Null Canvas
        _error(0, "Could not perform operation on Canvas as it was Null!");
        return 0;
    }; 
    if(canvas->setup == 0){ // Canvas didn't finish setting up
        _error(1, "Could not perform operation on Canvas as it was not setup!");
        return 0;
    }
    return 1;
}

// TODO: Make thread safe?
// Check to determine if the canvas has a texture to work with
int _canvas_has_loaded_stamp(PixelCanvas* canvas){
    if(!_canvas_operational(canvas)) return 0;
    if(canvas->stampTextureLoaded == 0){ // No texture has been loaded and or the flag has not been set.
        _error(2, "No Canvas texture is loaded, or the texture has not finished loading!");
    }
    return 1;
}


// =v= -v-  Private GPU Related Functions  -v- =v=

/**
 * @brief  Builds a shader and checks the error logs if applicable
 * @param  type: The Type of shader to build
 * @param  src: The source code (in GLSL) to compile on the GPU
 * @retval The GLuint of the the compiled shader
 */
GLuint _build_shader(GLenum type, ShaderSrc src){
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src.src, NULL);
    glCompileShader(shader);

    // This shouldn't apply to most, but it could be used if people edit the shaders and things don't work etc
    GLint ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if(!ok){
        int logSize = 512;
        char log[512]; // Must be the same, because MSVC Help Me
        glGetShaderInfoLog(shader, logSize, NULL, log);
        printf(" [ERROR] - Shader (%s) Failed to Compile: %s\n", src.id ,log); // This is printed, should not be an issue in prod
    }
    return shader;
}

/**
 * @brief  Builds the Program, both the vertex shader and fragment (or pixel) shader
 * @param  vecSrc: Vertex Shader source code
 * @param  fragSrc: Fragment Shader source code
 * @retval The GLuint id of the program
 */
GLuint _build_program(ShaderSrc vecSrc, ShaderSrc fragSrc){
    GLuint vert = _build_shader(GL_VERTEX_SHADER, vecSrc);
    GLuint frag = _build_shader(GL_FRAGMENT_SHADER, fragSrc);
    
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vert);
    glAttachShader(prog, frag);
    glLinkProgram(prog);

    glDeleteShader(vert);
    glDeleteShader(frag);
    return prog;
}

// Uploads a transform to the GPU, use window width and height
void _upload_transform(GLuint prog, Transform *t, int w, int h){
    float cosine = cosf(t->rot);
    float sine = sinf(t->rot);

    float col0[3] = { t->sx * cosine, t->sx * sine,   0.0f };
    float col1[3] = { -t->sy * sine,  t->sy * cosine, 0.0f };
    float col2[3] = { t->tx,          t->ty,          1.0f };

    glUniform3fv(glGetUniformLocation(prog, "uCol0"), 1, col0);
    glUniform3fv(glGetUniformLocation(prog, "uCol1"), 1, col1);
    glUniform3fv(glGetUniformLocation(prog, "uCol2"), 1, col2);

    glUniform1f(glGetUniformLocation(prog, "uAspectX"), 1.0f * w / h);
}

// 1 on success, 0 on failure
int _unload_current_GPU_stamp(PixelCanvas* can){
    GLuint tmp = can->stampTexture;
    can->stampTexture = 0;
    glDeleteTextures(1, &tmp);
}

// Returns generated GLuint Texture ID
GLuint _load_GPU_new_stamp_from_stbi(PixelCanvas* can, ImgMetaData* img){
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);

    GLenum format = (img->channel_count == 4) ? GL_RGBA : GL_RGB;

    glTexImage2D(GL_TEXTURE_2D, 0, format, img->width, img->height,
                 0, format, GL_UNSIGNED_BYTE, img->data);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glBindTexture(GL_TEXTURE_2D, 0);
    return tex;
}

GLuint _load_GPU_new_stamp_from_other(PixelCanvas* can){
    // TODO: TBD
}

// Places a color square with a given color, transform, and the choice to blend default of 0 = blend, other = no, 1 on success, 0 on failure
int _place_color_square(PixelCanvas* can, Color c, Transform* t, int blend){
    _upload_transform(can->solidColorProgram, t, can->winW, can->winH);
    glBindFramebuffer(GL_FRAMEBUFFER, can->FBO);
    glViewport(0,0,can->fbW,can->fbH);
    glUseProgram(can->solidColorProgram);

    if(blend){
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    glUniform4f(glGetUniformLocation(can->solidColorProgram, "uColor"), c.color_rgba[0], c.color_rgba[1], c.color_rgba[2], c.color_rgba[3]);
    _upload_transform(can->solidColorProgram, t, can->winW,  can->winH);
    glBindVertexArray(can->VAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

    if(blend) glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return 1;
}

// Places a stamp with a given transform and the choice to blend default of 0 = no blend, other = yes, blend, 1 on success, 0 on failure
int _place_stamp(PixelCanvas* can, Transform* t, int blend){
    glBindFramebuffer(GL_FRAMEBUFFER, can->FBO);
    glViewport(0,0,can->fbW,can->fbH);
    glUseProgram(can->stampProgram);
    
    if(blend){
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, can->stampTexture);
    glUniform1i(glGetUniformLocation(can->stampProgram, "uTexture"), 0);
    _upload_transform(can->stampProgram, t, can->winW, can->winH);
    glBindVertexArray(can->VAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

    if(blend) glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return 1;
}

// Uses the stored color value
void _set_clear_color(PixelCanvas* can){
    glClearColor(can->clear_color[0],
        can->clear_color[1],
        can->clear_color[2],
        can->clear_color[3]);
}

// Clears the canvas
int _clear_canvas(PixelCanvas* can){
    glBindFramebuffer(GL_FRAMEBUFFER, can->FBO);
    glViewport(0, 0, can->fbW, can->fbH);
    glClear(GL_COLOR_BUFFER_BIT);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return 1;
}

// Attempts to blit canvas, 1 on success, 0 on failure
int _blit_canvas(PixelCanvas* can){
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(can->blitProgram);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, can->fboTex);
    glUniform1i(glGetUniformLocation(can->blitProgram, "uTexture"), 0);
    glBindVertexArray(can->bVAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glfwSwapBuffers(can->win);
    return 1;
}


// =^= -^-  Private GPU Related Functions  -^- =^=

// GLFW Callback

void frameBufferSizeCallback(GLFWwindow* window, int w, int h) {
    glViewport(0, 0, w, h);
}

// Public Functions Declared in pixel_canvas.h

// Setup Helpers

void _setup_scene(PixelCanvas* can){
    GLuint VAO, VBO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Record VAO, VBO and EBO IDs
    can->VAO = VAO;
    can->VBO = VBO;
    can->EBO = EBO;
}

void _setup_blit(PixelCanvas* can){
    GLuint bVAO, bVBO, bEBO;
    glGenVertexArrays(1, &bVAO);
    glGenBuffers(1, &bVBO);
    glGenBuffers(1, &bEBO);
    glBindVertexArray(bVAO);
    glBindBuffer(GL_ARRAY_BUFFER, bVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(blitVerts), blitVerts, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, bEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Record values
    can->bVAO = bVAO;
    can->bVBO = bVBO;
    can->bEBO = bEBO;
}

void _create_FBO(PixelCanvas* can){
    GLuint fboTex;
    glGenTextures(1, &fboTex);
    glBindTexture(GL_TEXTURE_2D, fboTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, can->fbW, can->fbH, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    can->fboTex = fboTex;

    GLuint FBO;
    glGenFramebuffers(1, &FBO);
    glBindFramebuffer(GL_FRAMEBUFFER, FBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        _error(12, "FBO Incomplete!");
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    can->FBO = FBO;
}

PixelCanvas* CanvasSetup(int startWidth, int startHeight, const char* windowTitle){
    PixelCanvas* canvas = malloc(sizeof(PixelCanvas));

    // Setup GLFW

    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(startWidth, startHeight, windowTitle, NULL, NULL);
    if(window == NULL){
        _error(10, "Failed to create GLFW Window.");
        return NULL;
    }

    canvas->win = window;
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, frameBufferSizeCallback);

    // Setup GLAD

    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){
        _error(11, "GLAD Failed to Load.");
        glfwTerminate();
        return NULL;
    }

    // Setup window and set inital GL viewport

    glfwGetFramebufferSize(window, &canvas->fbW, &canvas->fbH);
    glfwGetWindowSize(window, &canvas->winW, &canvas->winH);
    glViewport(0, 0, canvas->fbW, canvas->fbH);

    // Build Programs

    canvas->solidColorProgram = _build_program(v_solid_color_src, f_solid_color_src);
    canvas->stampProgram = _build_program(v_stamp_src, f_stamp_src);
    canvas->blitProgram = _build_program(v_blit_src, f_blit_src);

    _setup_scene(canvas);

    _setup_blit(canvas);

    // Set defualt clear color:
    canvas->clear_color[0] = 0.0f;
    canvas->clear_color[1] = 0.0f;
    canvas->clear_color[2] = 0.0f;
    canvas->clear_color[3] = 1.0f;
    _set_clear_color(canvas); // Send to OpenGL

    _create_FBO(canvas);

    canvas->setup = 1;
    return canvas;
}

void CanvasCleanup(PixelCanvas* canvas){
    // Check to see if we even can clean it
    if(!_canvas_operational(canvas)) return;
    
    // Clean Programs
    glDeleteProgram(canvas->blitProgram);
    glDeleteProgram(canvas->solidColorProgram);
    glDeleteProgram(canvas->stampProgram);

    // Clean Vertex Arrays
    glDeleteVertexArrays(1, &canvas->VAO);
    glDeleteVertexArrays(1, &canvas->bVAO);

    // Clean Buffers
    glDeleteBuffers(1, &canvas->VBO);
    glDeleteBuffers(1, &canvas->EBO);
    glDeleteBuffers(1, &canvas->bVBO);
    glDeleteBuffers(1, &canvas->bEBO);

    // GLFW Ending
    glfwTerminate();

    // Fin
    free(canvas);
}

Color GetFloatColor(float r, float g, float b, float a){
    Color retval;
    retval.color_rgba[0] = _bound_float(1.0f, r, 0.0);
    retval.color_rgba[1] = _bound_float(1.0f, g, 0.0);
    retval.color_rgba[2] = _bound_float(1.0f, b, 0.0);
    retval.color_rgba[3] = _bound_float(1.0f, a, 0.0);
    return retval;
}

Color GetIntColor(int r, int g, int b, int a, int max){
    return GetFloatColor(r * 1.0f / max, g * 1.0f / max, b * 1.0f / max, a * 1.0f / max);
}

void SetCanvasClearColor(PixelCanvas* canvas, Color color_to_fill){
    if(!_canvas_operational(canvas)) return;
    for (int i = 0; i < 4; i++){
        canvas->clear_color[i] = color_to_fill.color_rgba[i];
    }
    _set_clear_color(canvas);
}

void ClearCanvas(PixelCanvas* canvas){
    if(!_canvas_operational(canvas)) return;
    _clear_canvas(canvas);
}

void DrawFillBox(PixelCanvas* canvas, Color color, int upper_l_x, int upper_l_y, int x_size, int y_size, float rotation){
    if(!_canvas_operational(canvas)) return;
    Transform transfromToUse = {0.0f, 0.0f, 1.0f, 1.0f, rotation};
    _apply_transform_scale_px(&transfromToUse, x_size, y_size, canvas->winH);
    _apply_transform_pos_px(&transfromToUse, upper_l_x, upper_l_y, x_size, y_size, canvas->winW, canvas->winH);
    _place_color_square(canvas, color, &transfromToUse, 1);
}

int LoadImageFile(PixelCanvas* canvas, const char* img_path){
    if(!_canvas_operational(canvas)) return 0;
    int had_img = canvas->stampTextureLoaded;
    // Mark Canvas as not Having Image
    canvas->stampTextureLoaded = 0;
    // Unload previous image (If needed)
    if(had_img){
        if(!_unload_current_GPU_stamp(canvas)){
            _error(3, "Could not Unload Texture from GPU.");
            return 0;
        }
    }
    // Load new STBI image
    ImgMetaData data = loadImage(img_path);
    if(data.data == NULL){ // Image failed to load
        _error(4, "Imaged via STBI Failed to Load.");
        return 0;
    }
    // Load data into shader / GPU
    GLuint tex = _load_GPU_new_stamp_from_stbi(canvas, &data);
    // Free CPU side image
    freeImage(&data);
    if(!tex){
        _error(5, "Failed to Upload STBI image data to GPU.");
        return 0;
    }
    canvas->stampTexture = tex;
    canvas->texH = data.height;
    canvas->texW = data.width;
    canvas->stampTextureLoaded = 1;
    return 1;
}

int LoadImageFileData(PixelCanvas* canvas, ImgMetaData* data){
    if(!_canvas_operational(canvas)) return 0;
    int had_img = canvas->stampTextureLoaded;
    canvas->stampTextureLoaded = 0;
    if(had_img){
        if(!_unload_current_GPU_stamp(canvas)){
            _error(3, "Could not Unload Texture from GPU.");
            return 0;
        }
    }
    GLuint tex = _load_GPU_new_stamp_from_stbi(canvas, data);
    if(!tex){
        _error(5, "Failed to Upload STBI image data to GPU.");
        return 0;
    }
    canvas->stampTexture = tex;
    canvas->texH = data->height;
    canvas->texW = data->width;
    canvas->stampTextureLoaded = 1;
    return 1;
}

int LoadImageData(PixelCanvas* canvas){
    if(!_canvas_operational(canvas)) return 0;
    // TODO: What param etc should go here?
    return 1;
}

int StampImageOnCanvas(PixelCanvas* canvas, int upper_l_x, int upper_l_y, float rotation){
    if(!_canvas_has_loaded_stamp(canvas)) return 0;
    Transform transfromToUse = {0.0f, 0.0f, 1.0f, 1.0f, rotation};
    _apply_transform_scale_px(&transfromToUse, canvas->texW, canvas->texH, canvas->winH);
    _apply_transform_pos_px(&transfromToUse, upper_l_x, upper_l_y, canvas->texW, canvas->texH, canvas->winW, canvas->winH);
    _place_stamp(canvas, &transfromToUse, 1);
    return 1;
}

int StampImageOnCanvasWithScale(PixelCanvas* canvas, int upper_l_x, int upper_l_y, int width, int height, float rotation){
    if(!_canvas_has_loaded_stamp(canvas)) return 0;
    Transform transfromToUse = {0.0f, 0.0f, 1.0f, 1.0f, rotation};
    _apply_transform_scale_px(&transfromToUse, width, height, canvas->winH);
    _place_stamp(canvas, &transfromToUse, 1);
    return 1;
}

void BlitCanvas(PixelCanvas* canvas){
    if(!_canvas_operational(canvas)) return;
    _blit_canvas(canvas);
}

GLFWwindow* GetGLFWWindow(PixelCanvas* canvas){
    if(!canvas->setup) return 0;
    return canvas->win;
}