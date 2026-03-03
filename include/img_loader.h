#ifndef IMAGE_LOADER
#define IMAGE_LOADER

typedef struct{
    int width;
    int height;
    int channel_count;
    unsigned char *data;
} ImgMetaData;

ImgMetaData loadImage(const char* imgPath);

// Returns -1 if invalid
int getIndex(ImgMetaData* data, int x, int y, int c);

void freeImage(ImgMetaData *data);

#endif