#ifndef TEXTURE_H
#define TEXTURE_H

#include "glide.h"

typedef struct {
    GrTexInfo      grTexInfo;      // Glide-structure for grTexSource / grTexDownloadMipMap
    FxU32          baseAddr;    // address in texture memory TMU
    char           filename[256];
    FxU32          mem_required;
    int            tmu;
    FxU32          width;
    FxU32          height;
} Texture;

int LoadTextureFrom3DF( const char *filename, Texture *texture);
int LoadTextureFromPCX(     const char *filename, Texture *texture);

#endif
