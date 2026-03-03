#ifndef IMAGE_LOADER
#define IMAGE_LOADER

typedef struct{
    int width;
    int height;
    int channel_count;
    unsigned char *data;
} ImgMetaData;

ImgMetaData loadImage(const char* imgPath);

void freeImage(ImgMetaData *data);

#endif