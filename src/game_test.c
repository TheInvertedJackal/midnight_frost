#include "pixel_canvas.h"
#include <stdio.h>

int can_W = 800;
int can_H = 600;
int tileset_size = 100;
const char* window_title = "Game Test";

void draw_tile_set(PixelCanvas* can, ImgMetaData * data, int x_offset, int y_offset){
    // Determine what area will be seen by the screen
    int startX = (-x_offset - tileset_size) / tileset_size;
    int startY = (-y_offset - tileset_size) / tileset_size;
    int endX = startX + 2 + can_W / tileset_size;
    int endY = startY + 2 + can_H / tileset_size;
    printf("Reading from %d, %d to %d, %d\n", startX, startY, endX, endY);
    for (int x = startX; x < endX; x++){
        for (int y = startY; y < endY; y++){
            int img_index = getIndex(data, x, y, 0);
            Color c;
            if(img_index == -1){
                c = GetFloatColor(.9f, .0f, .9f, 1.0f);
            } else {
                unsigned char* d = data->data;
                c = GetIntColor(d[img_index], d[img_index + 1], d[img_index + 2], 0xFF, 0xFF);
            }
            DrawFillBox(can, c, x * tileset_size + x_offset, y * tileset_size + y_offset, tileset_size, tileset_size, 0);
        }
    }
}

int main(){
    PixelCanvas* can = CanvasSetup(can_W, can_H, window_title);

    ImgMetaData world_map = loadImage("sprites/test_map.png");

    SetCanvasClearColor(can, GetFloatColor(.4f, .4f, .4f, 1.0f));

    GLFWwindow* can_win = GetGLFWWindow(can);

    int rot = 0;
    int count = 0;
    int x_offset = 0;
    int y_offset = 0;
    int speed = 3;
    int mult = 1;
    //glfwSwapInterval(0);
    while(!glfwWindowShouldClose(can_win)){
        // if(glfwGetKey(can_win, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        //     glfwSetWindowShouldClose(can_win, 1);
        if(glfwGetKey(can_win, GLFW_KEY_W) == GLFW_PRESS)
            y_offset += speed * mult;
        if(glfwGetKey(can_win, GLFW_KEY_S) == GLFW_PRESS)
            y_offset -= speed * mult;
        if(glfwGetKey(can_win, GLFW_KEY_A) == GLFW_PRESS)
            x_offset += speed * mult;
        if(glfwGetKey(can_win, GLFW_KEY_D) == GLFW_PRESS)
            x_offset -= speed * mult;
        if(glfwGetKey(can_win, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
            mult = 2;
        if(glfwGetKey(can_win, GLFW_KEY_LEFT_SHIFT) == GLFW_RELEASE)
            mult = 1;
        rot = (rot + 1) % 360;
        float use_rot =  rot / 180.0 * 3.14159265;
        ClearCanvas(can);
        draw_tile_set(can, &world_map, x_offset, y_offset);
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