/*
ppm_image_loader.h - this header file combines different file format loaders
2023-12-28, onion
*/

typedef struct kern_info kern_info;
struct kern_info
{
    u32 codepoint2;
    i32 advance;
};

// define some common stuff
typedef struct
{
    i32 width;
    i32 height;
    i32 stride;
    // assuming its 4 bytes per pixel
    i32 *pixels;
    // TODO: remove index, have some way of tracking loaded images
    i32 index;
    i32 xoff;
    i32 yoff;
    i32 advance;

    u32 kern_table_length;
    kern_info *kern_table;
} SimpleImage;

#pragma pack(push, 1)
typedef struct
{
    u16 magic_number;
    u32 file_size;
    u16 reserved1;
    u16 reserved2;
    u32 offset;
    // start of BITMAPINFOHEADER
    u32 header_size;
    i32 width;
    i32 height;
    u16 color_planes; // always 1
    u16 bits_per_pixel;
    u32 compression_method; // BI_RGB is 0 (most common)
    u32 raw_bmp_size;
    i32 horiz_resolution; // pixel per meter (?)
    i32 vertical_resolution; // pixel per meter (?)
    u32 num_colors;
    u32 num_important_colors; // ?
    
    u32 red_mask;
    u32 green_mask;
    u32 blue_mask;
} BitmapFileHeader;
#pragma pack(pop)

static SimpleImage global_nil_image = {};

static SimpleImage ParsePpmImage(MemoryArena *arena, string file_contents)
{
    SimpleImage result = global_nil_image;
    void *memory = file_contents.data;
    u32 memory_size = file_contents.count;
    u32 leftover_size = memory_size;
    if (memory_size)
    {
        char *line = (char*)memory;

        while (line[0] == '#')
        {
            line = FindNextLine(leftover_size, line, &leftover_size);
        }
        if (line[0] == 'P' && line[1] == '6')
        {
            i32 width;
            i32 height;
            i32 max_value;

            do
            {
                line = FindNextLine(leftover_size, line, &leftover_size);
            } while (line[0] == '#');
            
            line = ParseInteger(leftover_size, line, &leftover_size, &width);
            line = FindNextToken(leftover_size, line, &leftover_size);
            line = ParseInteger(leftover_size, line, &leftover_size, &height);
            line = FindNextToken(leftover_size, line, &leftover_size);
            line = ParseInteger(leftover_size, line, &leftover_size, &max_value);
            line = FindNextToken(leftover_size, line, &leftover_size);

            if (max_value <= 255)
            {
                result.width = width;
                result.height = height;

                result.pixels = ArenaPushArray(arena, width*height, i32);
                result.stride = width*sizeof(i32);

                char *buffer = line;
                for (int y = 0; y < height; y++)
                {
                    for (int x = 0; x < width; x++)
                    {
                        v4 color = {255.0f,
                            (f32)(buffer[y*width*3+x*3]),
                            (f32)(buffer[y*width*3+x*3+1]),
                            (f32)(buffer[y*width*3+x*3+2])};
                        result.pixels[y*width+x] = BGRAVec4ToU32(color);
                    }
                }
            }
        }
    }
    
    return result;
}

static SimpleImage ParseBmpImage(MemoryArena *arena, string file_contents)
{
    SimpleImage result = global_nil_image;
       
    void *memory = file_contents.data;

    BitmapFileHeader *header = (BitmapFileHeader*)memory;
    
    if (header->magic_number == 0x4d42) // 'MB'
    {
        if ((header->bits_per_pixel == 32) //&& (header->bits_per_pixel != 24)
            && ((header->compression_method == 0) || (header->compression_method == 3)))
        {
            if (header->compression_method == 0)
            {
                result.pixels = (int*)((u8*)memory + header->offset);
                result.width = header->width;
                result.height = header->height;
                result.stride = result.width*sizeof(i32);

                ASSERT(result.height > 0); // if image->height < 0, then the image is top-to-bottom
            }
            else
            {
                result.pixels = (int*)((u8*)memory + header->offset);
                result.width = header->width;
                result.height = header->height;
                result.stride = result.width*sizeof(i32);

                /*
                u32 red_mask = header->red_mask;
                u32 green_mask = header->green_mask;
                u32 blue_mask = header->blue_mask;
                u32 alpha_mask = ~(red_mask | green_mask | blue_mask);

                bit_scan_result = red_scan = FindLeastSignificantSetBit(red_mask);
                bit_scan_result = green_scan = FindLeastSignificantSetBit(green_mask);
                bit_scan_result = blue_scan = FindLeastSignificantSetBit(blue_mask);
                bit_scan_result = alpha_scan = FindLeastSignificantSetBit(alpha_mask);

                ASSERT(red_scan.found);
                ASSERT(green_scan.found);
                ASSERT(blue_scan.found);
                ASSERT(alpha_scan.found);

                i32 red_shift_up = 16;
                i32 green_shift_up = 8;
                i32 blue_shift_up = 0;
                i32 alpha_shift_up = 24;

                i32 red_shift_down = (i32)red_scan.index;
                i32 green_shift_down = (i32)green_scan.index;
                i32 blue_shift_down = (i32)blue_scan.index;
                i32 alpha_shift_down = (i32)alpha_scan.index;
                */
                /*
                u32 source_dest = image->pixels;
                for (i32 y = 0; y < image->height; y++)
                {
                    for (i32 x = 0; x < image->width; x++)
                    {
                        u32 c = *source_dest;

                        f32 r = (f32)((c & red_mask)   >> red_shift_down  );
                        f32 g = (f32)((c & green_mask) >> green_shift_down);
                        f32 b = (f32)((c & blue_mask)  >> blue_shift_down );
                        f32 a = (f32)((c & alpha_mask) >> alpha_shift_down);
                        f32 an = (a / 255.0f);

                        r *= an;
                        g *= an;
                        b *= an;

                        *source_dest = (((u32)(r + 0.5f) << red_shift_up) |
                                        ((u32)(g + 0.5f) << green_shift_up) |
                                        ((u32)(b + 0.5f) << blue_shift_up) |
                                        ((u32)(a + 0.5f) << alpha_shift_up));
                    }
                }*/
            }

            // NOTE: probably need to enable this to work on other platforms
            /*for (int y = 0; y < header->height; y++)
            {
                for (int x = 0; x < header->width; x++)
                {
                    image->pixels[(header->height)*header->width+x] = MakeColor(255,
                        (int)(((i8*)(image->pixels))[y*header->width*4+x*4]  ),
                        (int)(((i8*)(image->pixels))[y*header->width*4+x*4+1]),
                        (int)(((i8*)(image->pixels))[y*header->width*4+x*4+2])
                        );
                }
            }*/
        }
    }

	return result;
}




// function determines image format based on file extension and calls the actual image loader
static SimpleImage ParseImage(MemoryArena *arena, string file_contents, string filename)
{
    SimpleImage result = global_nil_image;

    if (file_contents.count)
    {
        if (filename.data[filename.count-1] == '\0')
        {
            filename.count--;
        }

        if (filename.count >= 4)
        {
            if (filename.data[filename.count-4] == '.')
            {
                if (filename.data[filename.count-3] == 'b')
                {
                    result = ParseBmpImage(arena, file_contents);
                }
                if (filename.data[filename.count-3] == 'p')
                {
                    result = ParsePpmImage(arena, file_contents);
                }
                if (result.pixels)
                {
                    //image->index = s->texture_count++;
                    result.index = 0;
                    uptr row = (uptr)result.pixels;
                    // Do the pre-multiplied alpha
                    for (i32 i = 0; i < result.height; i++)
                    {
                        uptr ptr = row;
                        for (i32 j = 0; j < result.width; j++)
                        {
                            u32 *pixel = ((u32*)(ptr));
                            v4 rgba255 = BGRAU32ToV4(*pixel);
                            v4 rgba1 = SRGB255ToLinear1(rgba255);
                            //f32 alpha = rgba.a / 255.0f;

                            rgba1.rgb = ScaleV3(rgba1.rgb, rgba1.a);

                            rgba255 = Linear1ToSRGB255(rgba1);
                            *pixel = BGRAVec4ToU32(rgba255);
                            ptr += 4;
                        }
                        row += result.stride;
                    }
                }
            }
        }
    }
    return result;
}

i32 MakeColor(i32 a, i32 r, i32 g, i32 b)
{
    i32 result = a << 24;
    result |= r << 16;
    result |= g << 8;
    result |= b << 0;
    return result;
}
static i32 SampleTexture(SimpleImage *img, f32 u, f32 v)
{
	if (u >= 0.0f && u <= 1.0f && v >= 0.0f && v <= 1.0f)
	{
		return img->pixels[img->width*(int)((img->height)*(1.0f-v)) + (int)(img->width*u)];
		//return img->pixels[img->width*(int)((img->height-1)*(1.0f-v)) + (int)(img->width*u)]; // TODO: which is correct?
	}
	return MakeColor(255, 241, 87, 236);
}

static Vec4 ColorIntToVec4(int color)
{
	u8 *b = (u8*)&color;
	v4 res = {(f32)b[2] / 255.0f,(f32)b[1] / 255.0f, (f32)b[0] / 255.0f, (f32)b[3] / 255.0f};
	return res;
}

static int ColorVec4ToInt(Vec4 v)
{
	int res = MakeColor((int)(v.a*255.0f), (int)(v.r*255.0f), (int)(v.g*255.0f), (int)(v.b*255.0f));
	return res;
}

static int BilinearSampleTexture(SimpleImage *img, f32 u, f32 v)
{
	if (u >= 0.0f && u <= 1.0f && v >= 0.0f && v <= 1.0f)
	{
		v = (1.0f-v);
		int sample0 = img->pixels[img->width*(int)((img->height)*(v)) + (int)(img->width*u)];
		int sample1 = img->pixels[img->width*(int)((img->height)*(v)) + (int)(img->width*u) + 1];
		int sample2 = img->pixels[img->width*(int)((img->height)*(v)+1) + (int)(img->width*u)];
		int sample3 = img->pixels[img->width*(int)((img->height)*(v)+1) + (int)(img->width*u) + 1];
		
		v4 v0 = ColorIntToVec4(sample0);
		v4 v1 = ColorIntToVec4(sample1);
		v4 v2 = ColorIntToVec4(sample2);
		v4 v3 = ColorIntToVec4(sample3);
		
		float t_x = (img->width*u - (int)(img->width*u));
		float t_y = (img->height*v - (int)(img->height*v));
		ASSERT(t_x >= 0.0f && t_x <= 1.0f && t_y >= 0.0f && t_y <= 1.0f);
		v4 result = LerpV4(LerpV4(v0, v1, t_x), LerpV4(v2, v3, t_x), t_y);
		
		return ColorVec4ToInt(result);
	}
	return MakeColor(255, 241, 87, 236);
}
