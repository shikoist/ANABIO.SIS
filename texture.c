// texture.c - texture operations
#include "texture.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "file.h"
#include "glide.h"
#include "text.h"

static FxU32 currentTexAddr[3] = {0, 0, 0}; // For each TMU

int LoadTextureFrom3DF(const char *filename, Texture* texture)
{
    Gu3dfInfo guInfo;
    int tmu = texture->tmu;
    
    // currentTexAddr[0] = grTexMinAddress(GR_TMU0); // This is how the font is occupied above

    if (tmu < 0 || tmu > 3) {
        printf("[LOAD] Found incorrect number of TMUs: %d\n", tmu);
        return -1;
    }

    memset(&guInfo, 0, sizeof(guInfo));

    if (!FileExists(filename))
    {
        printf("[ERROR] File %s is not found\n", filename);
        return -4;
    }
    //printf("Loading %s ...\n", filename);
    
    // 1. Reading the header
    if (gu3dfGetInfo(filename, &guInfo) == FXFALSE) {
        printf("Error on gu3dfGetInfo on %s\n", filename);
        return -1;
    }
    
    // 2. Allocating memory
    guInfo.data = malloc(guInfo.mem_required);
    if (!guInfo.data)
    {
        printf("Error on malloc, %d memory required \n", guInfo.mem_required);
        return -2;
    }
    //printf("malloc %d\n", guInfo.mem_required);
    if (currentTexAddr[tmu] + guInfo.mem_required > grTexMaxAddress(tmu))
    {
        printf("WARNING: Not enough texture memory in TMU%d for texture %s! %d > %d\n",
            tmu,
            filename,
            currentTexAddr[tmu] + guInfo.mem_required,
            grTexMaxAddress(tmu)
            );
    }
    texture->baseAddr = currentTexAddr[tmu];
    
    
    texture->mem_required = guInfo.mem_required;
    //slot->grInfo.data = malloc(guInfo.mem_required);
    
    //if (!slot->grInfo.data)
    //{
    //    printf("Error on malloc, %d memory required \n", guInfo.mem_required);
    //    return -2;
    //}
    //printf("malloc %d\n", guInfo.mem_required);

    // 3. Writing the pointer where the texture data will be loaded
    //guInfo.data = slot->grInfo.data;
    if (gu3dfLoad(filename, &guInfo) == FXFALSE)
    {
        printf("Error on gu3dfLoad\n");
        free(guInfo.data);
        guInfo.data = NULL;
        //free(slot->grInfo.data);
        //slot->grInfo.data = NULL;
        
        return -3;
    }
    //puts("gu3dfLoad OK");

    // 4. Filling GrTexInfo
    texture->grTexInfo.smallLod    = guInfo.header.small_lod;
    texture->grTexInfo.largeLod    = guInfo.header.large_lod;
    // texture->grTexInfo.smallLod    = 1;
    // texture->grTexInfo.largeLod    = 1;
    
    texture->grTexInfo.aspectRatio = guInfo.header.aspect_ratio;
    texture->grTexInfo.format      = guInfo.header.format;
    texture->grTexInfo.data        = guInfo.data; // Pointer to texture data
    texture->tmu                   = tmu;
    texture->width                 = guInfo.header.width;
    texture->height                = guInfo.header.height;

    strncpy(texture->filename, filename, sizeof(texture->filename) - 1);

    grTexDownloadMipMap(tmu,
        currentTexAddr[tmu],
        GR_MIPMAPLEVELMASK_BOTH,
        &texture->grTexInfo);
    
    // Freeing host-memory immediately after loading to VRAM
    //free(guInfo.data);
    //guInfo.data = NULL;
    //free(slot->grInfo.data);
    // slot->grTexInfo.data = NULL;   // no longer used

    

    //printf("[TMU%d] texture %s loaded at: %d\n", tmu, filename, (unsigned int)slot->baseAddr);


    currentTexAddr[tmu] += guInfo.mem_required; // Address for the next texture
    return 0;
}

// PCX-загрузчик: поддерживает 8-бит палитровый, 24-бит truecolor (3 плоскости)
// и монохром (1 бит). Всё разворачивается в RGB565 для Glide.
// Формат: 128-байтовый заголовок, RLE-пиксели, палитра 768 байт в конце (только 8-бит).

#pragma pack(1)
typedef struct {
    unsigned char  magic;           // 0x0A
    unsigned char  version;         // >= 5, если есть палитра в конце файла
    unsigned char  encoding;        // 1 = RLE
    unsigned char  bits_per_pixel;  // 1 или 8 на плоскость
    unsigned short xmin, ymin;      // обычно 0
    unsigned short xmax, ymax;      // размер-1
    unsigned short hres, vres;      // DPI, игнорируем
    unsigned char  palette_16[48];  // 16-цветная палитра (нужна для монохрома)
    unsigned char  reserved;
    unsigned char  num_planes;      // 1 или 3
    unsigned short bytes_per_line;  // может быть больше ширины (выравнивание)
    unsigned short palette_type;
    unsigned char  filler[58];
} PcxHeader;   // ровно 128 байт
#pragma pack()

// log2 для степени двойки
static int PcxLog2(int v)
{
    int r = 0;
    while (v > 1) { v >>= 1; r++; }
    return r;
}

/* Ближайшая степень двойки меньше или больше v, в зависимости что ближе
   с потолком 256 (лимит Voodoo 1) */
static int NextPow2Clamped(int v)
{
    int p = 1;
    while ((p << 1) <= v && p < 256) p <<= 1;
    return p;
}


/* Канонизация декодированного PCX в плотный RGB24-буфер.
   Возвращает malloc'нутый буфер width*height*3 или NULL. */
static unsigned char* CanonicalizeToRGB(const unsigned char* image,
                                        int width, int height,
                                        int row_bytes, int num_planes,
                                        int is_indexed, int is_truecolor,
                                        const unsigned char* palette,
                                        const unsigned char* pal16)
{
    unsigned char* rgb = (unsigned char*)malloc(width * height * 3);
    int y, x, p;

    if (!rgb) return NULL;

    for (y = 0; y < height; y++) {
        const unsigned char* src = image + y * row_bytes * num_planes;
        unsigned char* dst = rgb + y * width * 3;
        for (x = 0; x < width; x++) {
            int r, g, b;
            if (is_indexed) {
                int idx = src[x];
                r = palette[idx * 3 + 0];
                g = palette[idx * 3 + 1];
                b = palette[idx * 3 + 2];
            } else if (is_truecolor) {
                r = src[x];
                g = src[row_bytes + x];
                b = src[2 * row_bytes + x];
            } else {
                int bit = (src[x >> 3] >> (7 - (x & 7))) & 1;
                r = pal16[bit * 3 + 0]; 
                g = pal16[bit * 3 + 1];
                b = pal16[bit * 3 + 2];
            }
            dst[x * 3 + 0] = (unsigned char)r;
            dst[x * 3 + 1] = (unsigned char)g;
            dst[x * 3 + 2] = (unsigned char)b;
        }
        (void)p;
    }
    return rgb;
}

int LoadTextureFromPCX(const char *filename, Texture* texture)
{
    FILE* f;
    PcxHeader header;
    unsigned char palette[768];        // палитра 8-битного варианта
    unsigned short* converted = NULL;  // RGB565, w*h*2 байт
    int tmu, width, height, i, x, y;
    int row_bytes, line_bytes, run_length, value, aspect_diff, bit;
    unsigned char r, g, b;
    int is_indexed, is_truecolor, is_mono;
    unsigned char* image = NULL;
    unsigned char* rgb = NULL;
    int new_w = 0, new_h = 0;

    if (!texture) return -1;
    tmu = texture->tmu;
    if (tmu < 0 || tmu > 3) {
        printf("[LOAD] Found incorrect number of TMUs: %d\n", tmu);
        return -1;
    }

    if (!FileExists(filename)) {
        printf("[ERROR] File %s is not found\n", filename);
        return -4;
    }

    f = fopen(filename, "rb");
    if (!f) {
        printf("[ERROR] Cannot open %s\n", filename);
        return -1;
    }

    // 1. Заголовок: базовые проверки общие, вариант формата определяем по битам
    if (fread(&header, sizeof(header), 1, f) != 1 ||
        header.magic != 0x0A ||
        header.encoding != 1) {
        printf("[ERROR] %s is not a RLE-encoded PCX file\n", filename);
        fclose(f);
        return -1;
    }

    is_indexed   = (header.bits_per_pixel == 8 && header.num_planes == 1);
    is_truecolor = (header.bits_per_pixel == 8 && header.num_planes == 3);
    is_mono      = (header.bits_per_pixel == 1 && header.num_planes == 1);

    if (!is_indexed && !is_truecolor && !is_mono) {
        printf("[ERROR] %s: unsupported PCX layout (%d bits, %d planes) -\n"
               "        supported: 8-bit paletted, 24-bit RGB, 1-bit mono\n",
            filename, header.bits_per_pixel, header.num_planes);
        fclose(f);
        return -1;
    }

    // 16-бит в формате PCX не существует — если редактор такое предложил,
    // он сохранил что-то нестандартное. Отлавливаем явно:
    if (header.bits_per_pixel != 1 && header.bits_per_pixel != 8) {
        printf("[ERROR] %s: %d-bit PCX is not a valid format\n",
            filename, header.bits_per_pixel);
        fclose(f);
        return -1;
    }

    width  = header.xmax - header.xmin + 1;
    height = header.ymax - header.ymin + 1;
    row_bytes = header.bytes_per_line;

    if (row_bytes < width) {
        printf("[ERROR] %s has broken bytes_per_line\n", filename);
        fclose(f);
        return -1;
    }

    // Glide принимает только степени двойки
    // if ((1 << PcxLog2(width)) != width || (1 << PcxLog2(height)) != height) {
    //     printf("[ERROR] %s is %dx%d - Glide needs power-of-two sizes, resize or pad it\n",
    //         filename, width, height);
    //     fclose(f);
    //     return -5;
    // }

    // 2. Палитра — только для 8-битного варианта: последние 769 байт файла
    //    (маркер 0x0C + 768 байт RGB). Она есть только в PCX версии 5+.
    if (is_indexed) {
        if (header.version < 5) {
            printf("[ERROR] %s: palette requires PCX version 5+, file is version %d\n",
                filename, header.version);
            fclose(f);
            return -1;
        }
        if (fseek(f, -769, SEEK_END) != 0 || fgetc(f) != 0x0C ||
            fread(palette, 1, 768, f) != 768) {
            printf("[ERROR] %s has no 256-color palette at end\n", filename);
            fclose(f);
            return -1;
        }
    }

    // 3. ВАЖНО: откатываемся к пиксельным данным после заголовка
    fseek(f, sizeof(PcxHeader), SEEK_SET);

    // 4. Общий RLE-декодер. Строка = row_bytes * num_planes байт:
    //    в 24-битном PCX planes идут подряд (R...G...B...),
    //    в 1-битном биты пакуются в байты по 8 пикселей.
    //    RLE-состояние (run_length/value) живёт между строками:
    //    некоторые кодировщики позволяют run'ам пересекать границы строк.
    line_bytes = row_bytes * header.num_planes;

    image = (unsigned char*)malloc(line_bytes * height);

    new_w = NextPow2Clamped(width);
    new_h = NextPow2Clamped(height);

    converted = (unsigned short*)malloc(new_w * new_h * sizeof(unsigned short));

    if (!image || !converted) {
        free(image);
        free(converted);
        fclose(f);
        return -2;
    }

    /* 4. Декодируем ВЕСЬ RLE-поток в image: строка y файла -> image[y*line_bytes].
    RLE-состояние (run_length/value) живёт между строками. */
    run_length = 0;
    value = 0;
    for (y = 0; y < height; y++) {
        unsigned char* dst = image + y * line_bytes;
        for (i = 0; i < line_bytes; i++) {
            if (run_length == 0) {
                value = fgetc(f);
                if (value == EOF) {
                    printf("[ERROR] %s is truncated\n", filename);
                    free(image);
                    free(converted);
                    fclose(f);
                    return -1;
                }
                if ((value & 0xC0) == 0xC0) {
                    run_length = value & 0x3F;
                    value = fgetc(f);
                    if (value == EOF) value = 0;
                } else {
                    run_length = 1;
                }
            }
            dst[i] = (unsigned char)value;
            run_length--;
        }
    }

    /* 5. Канонизация в RGB24 */
    rgb = CanonicalizeToRGB(image, width, height, row_bytes, header.num_planes,
                            is_indexed, is_truecolor, palette, header.palette_16);
    free(image);
    image = NULL;

    if (!rgb) {
        free(converted);
        fclose(f);
        return -2;
    }

    /* 6. Ресайз до степени двойки + флип + квантование в 565.
       Строка y результата берёт строку (height-1-(y*height)/new_h) исходника. */
    for (y = 0; y < new_h; y++) {
        int sy = ((height - 1 - (y * height) / new_h)) * width * 3;  /* шаг = width! */
        for (x = 0; x < new_w; x++) {
            int sx = ((x * width) / new_w) * 3;
            r = rgb[sy + sx + 0];
            g = rgb[sy + sx + 1];
            b = rgb[sy + sx + 2];
            converted[y * new_w + x] =
                (unsigned short)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
        }
    }
    free(rgb);

    /* DEBUG: сплошной красный — разделяет «проблема данных» и «проблема Glide» */
    //for (i = 0; i < width * height; i++) converted[i] = 0xF800;
    
    // 6. Заполняем Texture — в точности как 3DF-путь (без изменений)
    // texture->grTexInfo.smallLod    = PcxLog2(width < height ? width : height);
    // texture->grTexInfo.largeLod    = PcxLog2(width > height ? width : height);
    //texture->grTexInfo.smallLod    = 0;
    //texture->grTexInfo.largeLod    = 0;

    /* Glide 2.x lod convention (see glide.h): GR_LOD_256 = 0, GR_LOD_1 = 8.
       The value counts DOWN from the 256 level, unlike the Glide 3
       GR_LOD_LOG2_* scheme. Verified experimentally on 0/1/7/8. */
    // texture->grTexInfo.smallLod = 8 - PcxLog2(width);
    // texture->grTexInfo.largeLod = 8 - PcxLog2(height);
    texture->grTexInfo.smallLod = 8 - PcxLog2(new_w  < new_h ? new_w : new_h);
    texture->grTexInfo.largeLod = 8 - PcxLog2(new_w  > new_h ? new_w  : new_h);

    
    aspect_diff = PcxLog2(new_w) - PcxLog2(new_h);
    texture->grTexInfo.aspectRatio = 3 - aspect_diff;  // 1x1=3, 2x1=2, 1x2=4
    texture->grTexInfo.format      = GR_TEXFMT_RGB_565;
    //texture->grTexInfo.format = GR_TEXFMT_ARGB_4444;
    texture->grTexInfo.data        = converted;
    texture->tmu                   = tmu;
    texture->width                 = (FxU32)new_w;
    texture->height                = (FxU32)new_h;

    if (currentTexAddr[tmu] + (FxU32)(new_w * new_h * 2) > grTexMaxAddress(tmu)) {
        printf("WARNING: Not enough texture memory in TMU%d for texture %s!\n",
            tmu, filename);
    }
    texture->baseAddr = currentTexAddr[tmu];
    texture->mem_required = (FxU32)(new_w * new_h * 2);

    strncpy(texture->filename, filename, sizeof(texture->filename) - 1);

    grTexDownloadMipMap(tmu,
        currentTexAddr[tmu],
        GR_MIPMAPLEVELMASK_BOTH,
        &texture->grTexInfo);

    currentTexAddr[tmu] += texture->mem_required;

    fclose(f);

    printf("[FILE] PCX texture %s loaded: %dx%d (scaled to: %dx%d) (%s) RGB565 at TMU%d\n",
        filename, width, height, new_w, new_h, 
        is_indexed ? "8-bit palette" : (is_truecolor ? "24-bit RGB" : "1-bit mono"),
        tmu);
    return 0;
}
