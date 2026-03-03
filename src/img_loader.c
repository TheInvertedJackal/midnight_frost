#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "img_loader.h"

ImgMetaData loadImage(const char* imgPath){
    ImgMetaData retval;
    retval.data = stbi_load(imgPath, &retval.width, &retval.height, &retval.channel_count, 0);
    return retval;
}

int getIndex(ImgMetaData* data, int x, int y, int c){
    if(x < 0 || x >= data->width) return -1;
    if(y < 0 || y >= data->height) return -1;
    if(c < 0 || c >= data->channel_count) return -1;
    return data->channel_count * (y * data->width + x) + c;
}

void freeImage(ImgMetaData *data){
    stbi_image_free(data->data);
}