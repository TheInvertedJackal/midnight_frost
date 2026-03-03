#ifndef OPENGL_PIXEL_CANVAS
#define OPENGL_PIXEL_CANVAS

#include "glad.h"
#include "glfw3.h"
#include "img_loader.h"

/* 
 * Public Error Code if things go wrong
 */
extern int _p_mac_pixel_canvas_error_code;

/* 
 * Public Error Code if things go wrong
 */
extern char* _p_mac_pixel_canvas_error_text;


/*
 * Gets the latest error code 
 */
int GetPixelCanvasErrorCode();

/*
 * Gets the latest error message 
 */
const char* GetPixelCanvasErrorMessage();

/*
 * Colors, stored in an r, g, b, a format
 */
typedef struct {
    float color_rgba[4];
} Color;

/*
 * Pixel Canvas:
 */
typedef struct {
    GLFWwindow* win; // GLFW Window instance pointer
    int fbW, fbH; // The frame buffer width and heigh
    int winW, winH; // Window width and height, may or may not match frame buffer due to OS settings etc
    GLuint solidColorProgram, stampProgram, blitProgram; // Shader program pointers to the GPU
    GLuint VAO, VBO, EBO; // Buffer data, only VAO needs to be worked with post setup, VBO and EBO are held for freeing later on
    GLuint bVAO, bVBO, bEBO; // Blit buffer data, same as above
    float clear_color[4]; // The background color to set when clar is called on the canvas.
    int texW, texH; // Texture Height and Width
    GLuint stampTexture; // The Stamp Texture ID, if in use
    int stampTextureLoaded; // True / False to determine if there is a stamp texture that can be used.
    GLuint fboTex; // Buffer texture ID
    GLuint FBO; // Frame buffer to write to and blit from
    int setup; // Set to 1 if set up correctly, 0 if not
} PixelCanvas;

/**
 * @brief  Sets up a pixel canvas, returns 0 if there was an issue
 * @note   Call GetPixelCanvasErrorCode and GetPixelCanvasErrorMessage to see what went wrong
 * @param  startWidth: Starting Width in px
 * @param  startHeight: Starting Height in px
 * @param  windowTitle: The window name
 * @retval The Canvas
 */
PixelCanvas* CanvasSetup(int startWidth, int startHeight, const char* windowTitle);

/**
 * @brief Deletes the Canvas and Reclaims all resources, consider any pointers to the canvas after calling this, as dangling.
 * @param  canvas: The canvas to cleanup
 * @retval None
 */
void CanvasCleanup(PixelCanvas* canvas);

/**
 * @brief  Creates a color struct, used for fill and clear operations
 * @note   Done in floating point math, values will be bounded from 0 to max. Ints are 32 bit and should be easy enough to work with.
 * @param  r: Red Value
 * @param  g: Green Value
 * @param  b: Blue Value
 * @param  a: Alpha Value
 * @param  max: The max value of whatever bit depth you're using.
 * @retval A Color stuct for future use
 */
Color GetIntColor(int r, int g, int b, int a, int max);

/**
 * @brief  Creates a color struct, used for fill and clear operations
 * @note   Done in floating point math, values will be bounded from 0 to 1
 * @param  r: Red Value
 * @param  g: Green Value
 * @param  b: Blue Value
 * @param  a: Alpha Value
 * @retval A Color stuct for future use
 */
Color GetFloatColor(float r, float g, float b, float a);

/**
 * @brief  Update the clear color of the background when clear is called on the canvas.
 * @note   Can take in whole values, ints on most systems are 32 bits, so promoting whatever data type you want shouldn't be an issue.
 * @param  canvas: Canvas to alter
 * @param  color_to_fill: The color to set
 * @retval None
 */
void SetCanvasClearColor(PixelCanvas* canvas, Color color_to_fill);

/**
 * @brief  Clears the Canvas with the set color, or black if no color has been set
 * @param  canvas: The canvas to call clear on
 * @retval None
 */
void ClearCanvas(PixelCanvas* canvas);

/**
 * @brief Draw a box of a specific color on the canvas
 * @note  Rotation is applied from the center, the upper x / y positions it, then rotation will rotate it from the center, whatever that may be.
 * @param  canvas: The canvas to draw on
 * @param  color: Color to fill with
 * @param  upper_l_x: The Left Upper X value to start at
 * @param  upper_l_y: The Left Upper Y value to start at
 * @param  x_size: How faw in the x axis to draw to the right
 * @param  y_size: How far down the y axis to draw
 * @param  rotation: Rotation in Radians, done from the center of the image
 * @retval None
 */
void DrawFillBox(PixelCanvas* canvas, Color color, int upper_l_x, int upper_l_y, int x_size, int y_size, float rotation); 

/**
 * @brief  Load in an image from a JPEG or PNG file
 * @note   Slower, if you use multiple of these images, load once and stamp multiple times
 * @param  canvas: Canvas to add stamp to
 * @param  img_path: The image path to read from.
 * @retval 0 if Success, 1 if Failure. Error read to error values
 */
int LoadImageFile(PixelCanvas* canvas, const char* img_path);

/**
 * @brief  Loads a stamp from RAM rather than file from STBI
 * @note   A bit faster, as it's loaded from RAM
 * @param  canvas: Canvas to add stamp to
 * @param  data: Data from RAM to read to GPU
 * @retval 0 if Success, 1 if Failure. Error read to error values
 */
int LoadImageFileData(PixelCanvas* canvas, ImgMetaData* data);

/**
 * @brief  TBD, Load in your own data. Will likely be faster if you have it in RAM!
 * @note   TODO: Make a way to format data etc.
 * @param  canvas: Canvas to load texture to
 * @retval 0 if Success, 1 if Failure. Error read to error values
 */
int LoadImageData(PixelCanvas* canvas);

/**
 * @brief  Stamps the loaded image onto the canvas at the given point, uses the default resolution as the size
 * @note   Rotation is performed in the same way as DrawFillBox
 * @param  canvas: Canvas to stamp on, must have stamp loaded already.
 * @param  upper_l_x: The upper left x pixel cord to place the image at.
 * @param  upper_l_y: The upper left y pixel cord to place the image at.
 * @param  rotation: Rotation in Radians, done from the center of the image
 * @retval 0 if Success, 1 if Failure. Error read to error values
 */
int StampImageOnCanvas(PixelCanvas* canvas, int upper_l_x, int upper_l_y, float rotation);

/**
 * @brief  Stamps the loaded image onto the canvas at the given point, lets the user decide the size of the image
 * @note   Image is resized to fix the specifed area, no clipping is done
 * @param  canvas: The canvas to stamp on
 * @param  upper_l_x: The upper left x pixel cord to place the image at.
 * @param  upper_l_y: The upper left y pixel cord to place the image at.
 * @param  width: The new width to use (Or Length on the X axis)
 * @param  height: The new height to use (Or Length down the Y axis)
 * @param  rotation: Rotation in Radians, done from the center of the image
 * @retval 0 if Success, 1 if Failure. Error read to error values
 */
int StampImageOnCanvasWithScale(PixelCanvas* canvas, int upper_l_x, int upper_l_y, int width, int height, float rotation);

/**
 * @brief  'Blits' the canvas, or displays whats in the buffer currently.
 * @param  canvas: The Canvas to blit
 * @retval None
 */
void BlitCanvas(PixelCanvas* canvas);

/**
 * @brief  Gets the GLFW window associated with the canvas
 * @note   Usefull if you know GLFW and want to process things like keyboard presses etc.
 * @param  canvas: The canvas to get the window from
 * @retval A pointer to the window
 */
GLFWwindow* GetGLFWWindow(PixelCanvas* canvas);

#endif