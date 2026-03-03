#include "pixel_canvas.h"
#include <stdio.h>

int can_W = 800;
int can_H = 600;
const char* window_title = "Canvas Test";

void get_index(ImgMetaData* d, int x, int y, int c){
    
}

void draw_tile_set(){

}

int main(){
    PixelCanvas* can = CanvasSetup(can_W, can_H, window_title);

    // ImgMetaData world_map = loadImage("map.png");

    SetCanvasClearColor(can, GetFloatColor(.4f, .4f, .4f, 1.0f));

    GLFWwindow* can_win = GetGLFWWindow(can);

    int rot = 0;
    int count = 0;
    int x_offset = 0;
    int y_offset = 0;
    int speed = 3;
    //glfwSwapInterval(0);
    while(!glfwWindowShouldClose(can_win)){
        // if(glfwGetKey(can_win, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        //     glfwSetWindowShouldClose(can_win, 1);
        if(glfwGetKey(can_win, GLFW_KEY_W) == GLFW_PRESS)
            y_offset -= speed;
        if(glfwGetKey(can_win, GLFW_KEY_S) == GLFW_PRESS)
            y_offset += speed;
        if(glfwGetKey(can_win, GLFW_KEY_A) == GLFW_PRESS)
            x_offset -= speed;
        if(glfwGetKey(can_win, GLFW_KEY_D) == GLFW_PRESS)
            x_offset += speed;
        rot = (rot + 1) % 360;
        float use_rot =  rot / 180.0 * 3.14159265;
        ClearCanvas(can);
        DrawFillBox(can, GetFloatColor(0.0f, 0.0f, 0.0f, 1.0f), 0 + x_offset, 0 + y_offset, 100, 100, 0);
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