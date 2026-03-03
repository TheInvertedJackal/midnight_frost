#include "pixel_canvas.h"
#include <stdio.h>

int can_W = 800;
int can_H = 600;
const char* window_title = "Canvas Test";

int main(){
    PixelCanvas* can = CanvasSetup(can_W, can_H, window_title);

    int ok = LoadImageFile(can, "smiley.png");
    if(!ok){
        printf("Error [%d]: %s", GetPixelCanvasErrorCode(), GetPixelCanvasErrorMessage());
        return 0;
    }

    SetCanvasClearColor(can, GetFloatColor(.5f, .5f, .8f, 1.0f));

    GLFWwindow* can_win = GetGLFWWindow(can);

    int rot = 0;
    int count = 0;
    //glfwSwapInterval(0);
    while(!glfwWindowShouldClose(can_win)){
        // if(glfwGetKey(can_win, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        //     glfwSetWindowShouldClose(can_win, 1);
        rot = (rot + 1) % 360;
        float use_rot =  rot / 180.0 * 3.14159265;
        ClearCanvas(can);
        //StampImageOnCanvasWithScale(can, 400,300,100,200, use_rot);
        DrawFillBox(can, GetFloatColor(0.0f, 0.0f, 0.0f, 1.0f), 0, 0, 100, 100, 0);
        // DrawFillBox(can, GetFloatColor(0.0f, 0.0f, 0.0f, 1.0f), 200, 0, 100, 100, 0);
        // DrawFillBox(can, GetFloatColor(0.0f, 0.0f, 0.0f, 1.0f), 200, 200, 100, 100, 0);
        // DrawFillBox(can, GetFloatColor(0.0f, 0.0f, 0.0f, 1.0f), 0, 200, 100, 100, 0);
        DrawFillBox(can,  GetFloatColor(0.0f, 0.0f, 0.0f, 1.0f), 100, 100, 200, 200, use_rot);
        BlitCanvas(can);
        
        glfwPollEvents();
        count += 1;
        if (count == 100){
            printf("100 Operations Performed\n");
            count = 0;
        }
    }

    CanvasCleanup(can);
    return 0;
}