/*
ASSET FILE FORMAT:
i32 ascent;
i32 descent;
i32 line_gap;

i32 glyph_count;

for (glyph_count)
    i32 width;
    i32 height;
    i32 xoff;
    i32 yoff;
    i32 advance;

    i32 kerning_count;
    for (kerning_count)
        i32 right_codepoint;
        i32 advance;
    
    i32 pixels[width*height];

for (glyph_count)
    u32 codepoint;
*/

#define STB_TRUETYPE_IMPLEMENTATION
#include "../third_party/stb_truetype.h"

#include "../base/base.h"

#include <stdio.h>

typedef struct
{
	i32 width;
	i32 height;
	i32 stride;
	// assuming its 4 bytes per pixel
	i32 *pixels;
	// TODO: remove index, have some way of tracking loaded images
	i32 index;
} SimpleImage;

char ttf_buffer[1<<25];

struct kern_info
{
    i32 codepoint2;
    i32 advance;
};

int main()
{
    stbtt_fontinfo font;

    //int codepoint = 'b';
    int width;
    int height;
    int xoff;
    int yoff;
    float height_in_pixels = 80.0f;
    
    fread(ttf_buffer, 1, 1<<25, fopen("c:/windows/fonts/arialbd.ttf", "rb"));
    stbtt_InitFont(&font, (const u8 *)ttf_buffer, stbtt_GetFontOffsetForIndex((const u8 *)ttf_buffer,0));

    FILE *asset_file = fopen("../assets/pack1.asset", "wb");
    i32 kerning_table_length = stbtt_GetKerningTableLength(&font);
    //fwrite(&kerning_table_length, sizeof(kerning_table_length), 1, asset_file);

    stbtt_kerningentry *table = (stbtt_kerningentry *)malloc(sizeof(stbtt_kerningentry)*kerning_table_length);
    stbtt_GetKerningTable(&font, table, kerning_table_length);

    
    


    char start_codepoint = ' ';
    char end_codepoint = '~';
    u32 image_count = end_codepoint - start_codepoint + 1;
    i32 *xoffs = (i32*)malloc(sizeof(i32)*image_count);
    i32 *yoffs = (i32*)malloc(sizeof(i32)*image_count);
    u32 wow = 0;
    
    

    i32 ascent;
    i32 descent;
    i32 lineGap;

    f32 scale = stbtt_ScaleForPixelHeight(&font, height_in_pixels);

    stbtt_GetFontVMetrics(&font, &ascent, &descent, &lineGap);

    // i32 baseline = (int) ((f32)ascent*scale);
    ascent = (int) ((f32)ascent*scale);
    descent = (int) ((f32)descent*scale);
    lineGap = (int) ((f32)lineGap*scale);

    fwrite(&ascent, sizeof(ascent), 1, asset_file);
    fwrite(&descent, sizeof(descent), 1, asset_file);
    fwrite(&lineGap, sizeof(lineGap), 1, asset_file);
    
    fwrite(&image_count, sizeof(image_count), 1, asset_file);

    
    printf("scale is %f\n", scale);
    printf("ascent %d, descent %d, line gap %d\n", ascent, descent, lineGap);
    // printf("%d %d %d\n", (u32)((f32)ascent*scale), (u32)((f32)descent*scale), (u32)((f32)lineGap*scale));

    // _ascent_ is the coordinate above the baseline the font extends; _descent_
    // is the coordinate below the baseline the font extends (i.e. it is typically negative)
    // _lineGap_ is the spacing between one row's descent and the next row's ascent...
    // so you should advance the vertical position by "*ascent - *descent + *lineGap"
    
    for (u32 codepoint = start_codepoint; codepoint <= end_codepoint; codepoint++)
    {
        u8 *bitmap = stbtt_GetCodepointBitmap(&font, 0, scale, codepoint, &width, &height, &xoff, &yoff);

        i32 advance, lsb;
        stbtt_GetCodepointHMetrics(&font, codepoint, &advance, &lsb);
        i32 scaled_advance = (i32)(scale*(f32)advance);
        
        fwrite(&width, sizeof(width), 1, asset_file);
        fwrite(&height, sizeof(height), 1, asset_file);
        fwrite(&xoff, sizeof(xoff), 1, asset_file);
        fwrite(&yoff, sizeof(yoff), 1, asset_file);
        fwrite(&scaled_advance, sizeof(scaled_advance), 1, asset_file);

        i32 kern_count = 0;
        i32 codepoint_count = end_codepoint - start_codepoint + 1;
        kern_info *kern_info_array = (kern_info*)malloc(sizeof(kern_info)*codepoint_count);
        i32 capacity = codepoint_count;
        for (u32 codepoint2 = start_codepoint; codepoint2 <= end_codepoint; codepoint2++)
        {
            i32 kern_advance = scale*stbtt_GetCodepointKernAdvance(&font, codepoint, codepoint2);
            if (kern_advance)
            {
                kern_info_array[kern_count].codepoint2 = codepoint2;
                kern_info_array[kern_count].advance = (i32)((f32)kern_advance*scale);
                kern_count++;
            }
        }
        
        fwrite(&kern_count, sizeof(kern_count), 1, asset_file);
        for (int i = 0; i < kern_count; i++)
        {
            i32 c2 = kern_info_array[i].codepoint2;
            i32 adv = kern_info_array[i].advance;
            fwrite(&c2, sizeof(c2), 1, asset_file);
            fwrite(&adv, sizeof(adv), 1, asset_file);
        }

        for (u32 j = 0; j < height; ++j)
        {
            for (u32 i = 0; i < width; ++i)
            {

                u8 strength = bitmap[(height-1-j)*width+i];
                u32 r = ((u32)strength) << 16;
                u32 g = ((u32)strength) << 8;
                u32 b = ((u32)strength) << 0;
                u32 a = ((u32)strength) << 24;
                u32 color = r | g | b | a;
                fwrite(&color, sizeof(color), 1, asset_file);
                putchar(" .:ioVM@"[bitmap[j*width+i]>>5]);
            }
            putchar('\n');
        }
        printf("%d %d, advance %d\n", xoff, yoff, scaled_advance);
        xoffs[wow] = xoff;
        yoffs[wow] = yoff;
        wow++;
    }

    wow = 0;
    for (u32 codepoint = start_codepoint; codepoint <= end_codepoint; codepoint++)
    {
        fwrite(&codepoint, sizeof(codepoint), 1, asset_file);
        xoff = xoffs[wow];
        yoff = yoffs[wow];
        wow++;
        // fwrite(&xoff, sizeof(xoff), 1, asset_file);
        // fwrite(&yoff, sizeof(yoff), 1, asset_file);
    }
    
    return 0;
}
