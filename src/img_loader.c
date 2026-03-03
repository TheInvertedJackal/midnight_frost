#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "img_loader.h"

ImgMetaData loadImage(const char* imgPath){
    ImgMetaData retval;
    retval.data = stbi_load(imgPath, &retval.width, &retval.height, &retval.channel_count, 0);
    return retval;
}

void freeImage(ImgMetaData *data){
    stbi_image_free(data->data);
}