/*
platform_simple_renderer.h - (platform independent) core of all smaller projects that draws things on the screen
2023-09-18, onion
*/


static SimpleImage MakeEmptyBitmap(MemoryArena *arena, i32 width, i32 height, b32 clear_to_zero)
{
    SimpleImage result = {};
    
    result.width = width;
    result.height = height;
    result.stride = width*4;
    i32 total_size = width*height*4;
    result.pixels = (i32*)ArenaPush(arena, total_size, clear_to_zero);

    return result;
}

static i32 PlatformDrawPixel(PlatformBitBuffer *bitBuff, i32 x, i32 y, i32 color)
{
    if (x < 0 || x >= bitBuff->width || y < 0 || y >= bitBuff->height)
    {
        return -1;
    }
    if (bitBuff->is_top_to_bottom)
    {
        y = bitBuff->height - y - 1;
    }
    ((i32*)(bitBuff->bits))[y*(bitBuff->stride/4)+x] = color;
    return 0;
}

static i32 PlatformDrawLine(PlatformBitBuffer *bitBuff, i32 x1, i32 y1, i32 x2, i32 y2, i32 color)
{
    // https://en.wikipedia.org/wiki/Bresenham%27s_line_algorithm
    // TODO: add edge cases for horizontal and vertical lines
    i32 dx = ABS(x2 - x1);
    i32 sx = x1 < x2 ? 1 : -1;
    i32 dy = -ABS(y2 - y1);
    i32 sy = y1 < y2 ? 1 : -1;
    i32 error = dx + dy;
    
    while (true)
	{
        PlatformDrawPixel(bitBuff, x1, y1, color);
        if (x1 == x2 && y1 == y2) break;
        i32 e2 = 2 * error;
        if (e2 >= dy)
		{
            if (x1 == x2) break;
            error = error + dy;
            x1 = x1 + sx;
        }
        if (e2 <= dx)
		{
            if (y1 == y2) break;
            error = error + dx;
            y1 = y1 + sy;
        }
    }
	
	return 0;
}

// Vertical gradient, probably very inefficient
static i32 DrawGradientScreen(PlatformBitBuffer *bitBuff, i32 s_red, i32 s_green, i32 s_blue, i32 e_red, i32 e_blue, i32 e_green)
{
    for (i32 i = 0; i < bitBuff->width; i++)
    {
        for (i32 j = 0; j < bitBuff->height; j++)
        {
        	
            i32 color = MakeColor(255,
                (i32)(s_red+  (f32)(e_red-s_red)/bitBuff->height*j    ),
                (i32)(s_green+(f32)(e_green-s_green)/bitBuff->height*j),
                (i32)(s_blue+ (f32)(e_blue-s_blue)/bitBuff->height*j  ));
            PlatformDrawPixel(bitBuff, i, j, color);
        }
    }
    return 0;
}
static void DrawGradientScreenv(PlatformBitBuffer *bitBuff, v3 start_rgb, v3 end_rgb)
{
    v3 delta_rgb = ScaleV3(SubV3(end_rgb, start_rgb), 1.0f / (f32)bitBuff->height);
    for (i32 i = 0; i < bitBuff->width; i++)
    {
        for (i32 j = 0; j < bitBuff->height; j++)
        {
            i32 color = MakeColor(255,
                (i32)(start_rgb.r+delta_rgb.r*j)*255,
                (i32)(start_rgb.g+delta_rgb.g*j)*255,
                (i32)(start_rgb.b+delta_rgb.b*j)*255);
            PlatformDrawPixel(bitBuff, i, j, color);
        }
    }
}
static void SwapI32(i32 *one, i32 *two)
{
    i32 temp = *one;
    *one = *two;
    *two = temp;
}
static void SwapF32(f32 *one, f32 *two)
{
    f32 temp = *one;
    *one = *two;
    *two = temp;
}
static void SwapV2(v2 *one, v2 *two)
{
    v2 temp = *one;
    *one = *two;
    *two = temp;
}
static void SwapV3(v3 *one, v3 *two)
{
    v3 temp = *one;
    *one = *two;
    *two = temp;
}
static void DrawSimpleRectangle(PlatformBitBuffer *bitBuff, v2 min, v2 max, v4 color)
{
    i32 min_x = RoundF32ToI32(min.x * bitBuff->width);
    i32 min_y = RoundF32ToI32(min.y * bitBuff->height);
    i32 max_x = RoundF32ToI32(max.x * bitBuff->width);
    i32 max_y = RoundF32ToI32(max.y * bitBuff->height);
    
    if (min_x < 0)
    {
        min_x = 0;
    }
    if (min_y < 0)
    {
        min_y = 0;
    }
    if (max_x > bitBuff->width)
    {
        max_x = bitBuff->width;
    }
    if (max_y > bitBuff->height)
    {
        max_y = bitBuff->height;
    }
    
    //i32 color_ = 0xFFFF0000;
    i32 color_ = (RoundF32ToI32(color.r * 255.0f) << 16) |
                 (RoundF32ToI32(color.g * 255.0f) << 8) |
                 (RoundF32ToI32(color.b * 255.0f) << 0) |
                 (RoundF32ToI32(color.a * 255.0f) << 24);
    u8 *row = (u8*)bitBuff->bits + bitBuff->stride*min_y;
    for (i32 y = min_y; y < max_y; y++)
    {
        i32 *pixel = (i32*)row + min_x;
        for (i32 x = min_x; x < max_x; x++)
        {
            *pixel = color_;
            pixel++;
        }
        row += bitBuff->stride;
    }
}

static v3 SampleEnvironmentMap(v2 screen_uv, v3 normal, f32 roughness, environment_map *map)
{
    v3 result = normal;
    return result;
}

static void MakeSphereNormalMap(SimpleImage *bitmap, f32 roughness)
{
    f32 inv_width  = 1.0f / (1.0f - bitmap->width);
    f32 inv_height = 1.0f / (1.0f - bitmap->height);
    
    
    uptr row = (uptr)bitmap->pixels;
    for (i32 y = 0; y < bitmap->height; y++)
    {
        u32 *pixel = (u32*)row;
        for (i32 x = 0; x < bitmap->width; x++)
        {
            v2 bitmap_uv = {inv_width*(f32)x, inv_height*(f32)y};
            
            v3 normal = {2.0f*bitmap_uv.x - 1.0f, 2.0f*bitmap_uv.y - 1.0f, 0.0f};
            normal.z = SquareRoot(1.0f - MIN(1.0f, Square(normal.x) + Square(normal.y)));
            
            normal = NozV3(normal);
            
            v4 color = {255.0f*(0.5f*normal.x+1.0f), 255.0f*(0.5f*normal.y+1.0f), 127.0f*normal.z, 255.0f*roughness};
            
            *pixel = BGRAVec4ToU32(color);
        }
        
        row += bitmap->stride;
    }
}

// TODO: move to math .h file
static v2 NegateV2(v2 a)
{
    v2 result = V2(-a.x, -a.y);
    return result;
}

static void DrawRectangleSlowly(PlatformBitBuffer *bitBuff,
                                v2 origin,
                                v2 x_axis,
                                v2 y_axis,
                                v4 color,
                                SimpleImage *texture,
                                SimpleImage *normal_map,
                                environment_map *top,
                                environment_map *middle,
                                environment_map *bottom)
{
    color.rgb = ScaleV3(color.rgb, color.a);
    
    v2 screen = {(f32)bitBuff->width, (f32)bitBuff->height};
    // from [0..1] to screen coordinates
    origin = HadamardV2(origin, screen);
    x_axis = HadamardV2(x_axis, screen);
    y_axis = HadamardV2(y_axis, screen);
    //y_axis = Perp(x_axis);
    
    //origin = screen/2.0f;
    
    v2 inv_length_sq = V2(1.0f / LengthSqV2(x_axis), 1.0f / LengthSqV2(y_axis));
    
    v2 points[4];
    points[0] = origin;
    points[1] = AddV2(origin, x_axis);
    points[2] = AddV2(AddV2(origin, x_axis), y_axis);
    points[3] = AddV2(origin, y_axis);
    
    
    f32 min_x = screen.x;//FloorF32ToI32(min.x * bitBuff->width);
    f32 min_y = screen.y;//CeilF32ToI32(min.y * bitBuff->height);
    f32 max_x = 0.0f;//FloorF32ToI32(max.x * bitBuff->width);
    f32 max_y = 0.0f;//CeilF32ToI32(max.y * bitBuff->height);
    
    for (i32 i = 0; i < 4; i++)
    {
        min_x = MIN(points[i].x, min_x);
        min_y = MIN(points[i].y, min_y);
        max_x = MAX(points[i].x, max_x);
        max_y = MAX(points[i].y, max_y);
    }

    min_x = MAX(min_x, 0.0f);
    min_y = MAX(min_y, 0.0f);
    max_x = MIN(max_x, screen.width);
    max_y = MIN(max_y, screen.height);
    
    v2i imin = {FloorF32ToI32(min_x), CeilF32ToI32(min_y)};
    v2i imax = {FloorF32ToI32(max_x), CeilF32ToI32(max_y)};
    
    //i32 color_ = 0xFFFF0000;
    
    u8 *row = (u8*)bitBuff->bits + bitBuff->stride*imin.y;
    for (i32 y = imin.y; y < imax.y; y++)
    {
        i32 *pixel = (i32*)row + imin.x;
        for (i32 x = imin.x; x < imax.x; x++)
        {
            v2 point = {(f32)x, (f32)y};

            v2 d = SubV2(point, origin);
            b32 edge0 = 0 >= DotProdV2(d, Perp(y_axis)); // left
            b32 edge1 = 0 >= DotProdV2(d, NegateV2(Perp(x_axis))); // bottom
            b32 edge2 = 0 >= DotProdV2(SubV2(d, x_axis), NegateV2(Perp(y_axis))); // right
            b32 edge3 = 0 >= DotProdV2(SubV2(d, y_axis), Perp(x_axis)); // top

            
            if (edge0 && edge1 && edge2 && edge3)
            {
                i32 color_ = (RoundF32ToI32(color.r * 255.0f) << 16) |
                             (RoundF32ToI32(color.g * 255.0f) << 8)  |
                             (RoundF32ToI32(color.b * 255.0f) << 0)  |
                             (RoundF32ToI32(color.a * 255.0f) << 24);
                if (texture)
                {
                    v2 screen_uv = {(f32)x / screen.width, (f32)y / screen.height};

                    v2 uv = V2(inv_length_sq.x * DotProdV2(d, x_axis), inv_length_sq.y * DotProdV2(d, y_axis));
                    //color_ = SampleTexture(texture, uv.u, uv.v);

                    // TODO: figure out a way to sample from a full texture
                    f32 tPx = uv.u * (f32)(texture->width - 2);
                    f32 tPy = uv.v * (f32)(texture->height - 2);

                    i32 tx = (i32)tPx;
                    i32 ty = (i32)tPy;

                    f32 fx = tPx - (f32)tx;
                    f32 fy = tPy - (f32)ty;

                    if ((tx >= 0 && tx < texture->width - 2) &&
                        (ty >= 0 && ty < texture->height - 2))
                    {
                        u8 *texelPtr = (u8*)(texture->pixels) + ty*texture->stride + tx*4;

                        u32 texelAValue = *((u32*)texelPtr);
                        u32 texelBValue = *((u32*)(texelPtr + 4));
                        u32 texelCValue = *((u32*)(texelPtr + texture->stride));
                        u32 texelDValue = *((u32*)(texelPtr + texture->stride + 4));

                        v4 texelA = BGRAU32ToV4(texelAValue);
                        v4 texelB = BGRAU32ToV4(texelBValue);
                        v4 texelC = BGRAU32ToV4(texelCValue);
                        v4 texelD = BGRAU32ToV4(texelDValue);

                        texelA = SRGB255ToLinear1(texelA);
                        texelB = SRGB255ToLinear1(texelB);
                        texelC = SRGB255ToLinear1(texelC);
                        texelD = SRGB255ToLinear1(texelD);

                        v4 texel = LerpV4(LerpV4(texelA, texelB, fx), LerpV4(texelC, texelD, fx), fy);

                        if (normal_map)
                        {
                            u8 *normalPtr = (u8*)(normal_map->pixels) + ty*normal_map->stride + tx*4;

                            u32 normalAValue = *((u32*) normalPtr);
                            u32 normalBValue = *((u32*)(normalPtr + 4));
                            u32 normalCValue = *((u32*)(normalPtr + normal_map->stride));
                            u32 normalDValue = *((u32*)(normalPtr + normal_map->stride + 4));

                            v4 normalA = BGRAU32ToV4(normalAValue);
                            v4 normalB = BGRAU32ToV4(normalBValue);
                            v4 normalC = BGRAU32ToV4(normalCValue);
                            v4 normalD = BGRAU32ToV4(normalDValue);

                            //normalA = SRGB255ToLinear1(normalA);
                            //normalB = SRGB255ToLinear1(normalB);
                            //normalC = SRGB255ToLinear1(normalC);
                            //normalD = SRGB255ToLinear1(normalD);

                            v4 normal = LerpV4(LerpV4(normalA, normalB, fx), LerpV4(normalC, normalD, fx), fy);

                            environment_map *far_map = 0;
                            f32 t_far_map = 0.0f;
                            f32 t_env_map = normal.z;
                            if (t_env_map < 0.25f)
                            {
                                far_map = bottom;
                                t_far_map = 1.0f - (t_env_map / 0.25f);
                            }
                            else if (t_env_map > 0.75f)
                            {
                                far_map = top;
                                t_far_map = (1.0f - t_env_map) / 0.25f;
                            }
                            v3 light_color = SampleEnvironmentMap(screen_uv, normal.xyz, normal.w, middle);
                            if (far_map)
                            {
                                v3 far_map_color = SampleEnvironmentMap(screen_uv, normal.xyz, normal.w, far_map);
                                light_color = LerpV3(far_map_color, light_color, t_far_map);
                            }

                            texel.rgb = HadamardV3(texel.rgb, light_color);
                        }

                        texel = HadamardV4(texel, color);

                        v4 dest = { (f32)((*pixel >> 16) & 0xff),
                                    (f32)((*pixel >>  8) & 0xff),
                                    (f32)((*pixel >>  0) & 0xff),
                                    (f32)((*pixel >> 24) & 0xff)};
                        dest = SRGB255ToLinear1(dest);


                        v4 blended = AddV4(ScaleV4(dest, 1.0f - texel.a), texel);


                        v4 blended255 = Linear1ToSRGB255(blended);

                        color_ = ((u32)(blended255.a + 0.5f) << 24) |
                                 ((u32)(blended255.r + 0.5f) << 16) |
                                 ((u32)(blended255.g + 0.5f) << 8) |
                                 ((u32)(blended255.b + 0.5f));
                        }
                    }
                *pixel = color_;
            }
            pixel++;
        }
        row += bitBuff->stride;
    }
}

f32 edge_function(v2 a, v2 b, v2 c)
{
    return (c.x - a.x) * (b.y - a.y) - (c.y - a.y) * (b.x - a.x);
}

static void newTextureTriangle(PlatformBitBuffer *bitBuff,
                    v3 vec0, v3 vec1, v3 vec2,
                    v3 tv0, v3 tv1, v3 tv2,
                    SimpleImage *img, f32 *depth_buffer, v4 color,
                    i32 x_min, i32 y_min, i32 x_max, i32 y_max)
{
#if 1
	vec0.x = vec0.x*bitBuff->width;
	vec0.y = vec0.y*bitBuff->height;
	vec1.x = vec1.x*bitBuff->width;
	vec1.y = vec1.y*bitBuff->height;
	vec2.x = vec2.x*bitBuff->width;
	vec2.y = vec2.y*bitBuff->height;
#else
	vec0.x = v0.x*(bitBuff->width -1);
	vec0.y = vec0.y*(bitBuff->height-1);
	vec1.x = vec1.x*(bitBuff->width -1);
	vec1.y = vec1.y*(bitBuff->height-1);
	vec2.x = vec2.x*(bitBuff->width -1);
	vec2.y = vec2.y*(bitBuff->height-1);
#endif
    vec0.z = 1 / vec0.z;
	vec1.z = 1 / vec1.z;
	vec2.z = 1 / vec2.z;
	
	tv0 = ScaleV3(tv0, vec0.z);
    tv1 = ScaleV3(tv1, vec1.z);
    tv2 = ScaleV3(tv2, vec2.z);
	
	f32 area = edge_function(vec0.xy, vec1.xy, vec2.xy);
	
	u32 test = MAX(y_min, (i32)MIN(MIN(vec0.y, vec1.y), vec2.y));
	u32 test2 = MAX(x_min, (i32)MIN(MIN(vec0.x, vec1.x), vec2.x));
	
	u32 test3 = MIN(y_max, (i32)MAX(MAX(vec0.y, vec1.y), vec2.y));
	u32 test4 = MIN(x_max, (i32)MAX(MAX(vec0.x, vec1.x), vec2.x));
	
	for (u32 j = test; j < test3; ++j)
	{
        for (u32 i = test2; i < test4; ++i)
		{
            v2 p = V2(i + 0.5f, j + 0.5f);
            f32 w0 = edge_function(vec1.xy, vec2.xy, p);
            f32 w1 = edge_function(vec2.xy, vec0.xy, p);
            f32 w2 = edge_function(vec0.xy, vec1.xy, p);
            if ((w0 >= 0 && w1 >= 0 && w2 >= 0) || (w0 < 0 && w1 < 0 && w2 < 0))
			//if (w0 >= 0 && w1 >= 0 && w2 >= 0)
			{
				w0 /= area;
				w1 /= area;
				w2 /= area;
				
				f32 oneOverZ = vec0.z * w0 + vec1.z * w1 + vec2.z * w2;
				f32 z = 1 / oneOverZ;
				if (depth_buffer && z < depth_buffer[j*bitBuff->width + i])
				{
					f32 s = w0 * tv0.u + w1 * tv1.u + w2 * tv2.u;
					f32 t = w0 * tv0.v + w1 * tv1.v + w2 * tv2.v;
					s *= z;
					t *= z;
					
					//i32 color_ = MakeColor(1*255, r*255, g*255, b*255);
					i32 color_ = SampleTexture(img, s, t);
					//i32 color_ = BilinearSampleTexture(img, s, t);
					Vec4 unpacked = ColorIntToVec4(color_);
					color_ = MakeColor((i32)(unpacked.a*color.a*255.0f), (i32)(unpacked.r*color.r*255.0f), (i32)(unpacked.g*color.g*255.0f), (i32)(unpacked.b*color.b*255.0f));
					//color_ = 0x0;
					PlatformDrawPixel(bitBuff, i, j, color_);
					depth_buffer[j*bitBuff->width + i] = z;
				}
                else
                {
					// ...
				}
               
            }
        }
    }
	//ASSERT(0);
}
static i32 TextureTriangle(PlatformBitBuffer *bitBuff,
					i32 x1, i32 y1, f32 u1, f32 v1, f32 w1,
					i32 x2, i32 y2, f32 u2, f32 v2, f32 w2,
					i32 x3, i32 y3, f32 u3, f32 v3, f32 w3,
					SimpleImage* img, f32* depth_buffer, Vec4 color)
{
	i32 color_ = MakeColor((i32)(color.a*255.0f), (i32)(color.r*255), (i32)(color.g*255), (i32)(color.b*255));
	//w1 = w2 = w3 = 1.0f;
	if (y2 < y1)
	{
		SwapI32(&x1, &x2);
		SwapI32(&y1, &y2);
		
		SwapF32(&u1, &u2);
		SwapF32(&v1, &v2);
		SwapF32(&w1, &w2);
	}
	if (y3 < y1)
	{
		SwapI32(&x1, &x3);
		SwapI32(&y1, &y3);
		
		SwapF32(&u1, &u3);
		SwapF32(&v1, &v3);
		SwapF32(&w1, &w3);
	}
	if (y3 < y2)
	{
		SwapI32(&x2, &x3);
		SwapI32(&y2, &y3);

		SwapF32(&u2, &u3);
		SwapF32(&v2, &v3);
		SwapF32(&w2, &w3);
	}

	i32 dy1 = y2 - y1;
	i32 dx1 = x2 - x1;
	f32 dv1 = v2 - v1;
	f32 du1 = u2 - u1;
	f32 dw1 = w2 - w1;

	i32 dy2 = y3 - y1;
	i32 dx2 = x3 - x1;
	f32 dv2 = v3 - v1;
	f32 du2 = u3 - u1;
	f32 dw2 = w3 - w1;

	f32 tex_u, tex_v, tex_w;

	f32 dax_step = 0, dbx_step = 0,
		du1_step = 0, dv1_step = 0,
		du2_step = 0, dv2_step = 0,
		dw1_step=0, dw2_step=0;

	if (dy1)
	{		
		dax_step = dx1 / (f32)ABS(dy1);
		du1_step = du1 / (f32)ABS(dy1);
		dv1_step = dv1 / (f32)ABS(dy1);
		dw1_step = dw1 / (f32)ABS(dy1);
	}
	if (dy2) 
	{
		dbx_step = dx2 / (f32)ABS(dy2);
		du2_step = du2 / (f32)ABS(dy2);
		dv2_step = dv2 / (f32)ABS(dy2);
		dw2_step = dw2 / (f32)ABS(dy2);
	}

	
	if (dy1)
	{
		for (i32 i = y1; i <= y2; i++)
		{
			i32 ax = x1 + (i32)((f32)(i - y1)*dax_step);
			i32 bx = x1 + (i32)((f32)(i - y1)*dbx_step);

			f32 tex_su = u1 + (f32)(i - y1) * du1_step;
			f32 tex_sv = v1 + (f32)(i - y1) * dv1_step;
			f32 tex_sw = w1 + (f32)(i - y1) * dw1_step;

			f32 tex_eu = u1 + (f32)(i - y1) * du2_step;
			f32 tex_ev = v1 + (f32)(i - y1) * dv2_step;
			f32 tex_ew = w1 + (f32)(i - y1) * dw2_step;

			if (ax > bx)
			{
				SwapI32(&ax, &bx);
				SwapF32(&tex_su, &tex_eu);
				SwapF32(&tex_sv, &tex_ev);
				SwapF32(&tex_sw, &tex_ew);
			}

			tex_u = tex_su;
			tex_v = tex_sv;
			tex_w = tex_sw;

			f32 tstep = 1.0f / ((f32)(bx - ax));
			f32 t = 0.0f;

			for (i32 j = ax; j < bx; j++)
			{
				tex_u = (1.0f - t) * tex_su + t * tex_eu;
				tex_v = (1.0f - t) * tex_sv + t * tex_ev;
				tex_w = (1.0f - t) * tex_sw + t * tex_ew;
				
				if (depth_buffer && tex_w > depth_buffer[i*bitBuff->width + j])
				{
					color_ = SampleTexture(img, tex_u / tex_w, tex_v / tex_w);
					//i32 color_ = MakeColor(color.a, color.r, color.g, color.b);
					PlatformDrawPixel(bitBuff, j, i, color_);
					depth_buffer[i*bitBuff->width + j] = tex_w;
				} else {
					//PlatformDrawPixel(bitBuff, j, i, 0xFFFFFFFF);
				}
				
				t += tstep;
			}

		}
	}

	dy1 = y3 - y2;
	dx1 = x3 - x2;
	dv1 = v3 - v2;
	du1 = u3 - u2;
	dw1 = w3 - w2;

	if (dy1) dax_step = dx1 / (f32)ABS(dy1);
	if (dy2) dbx_step = dx2 / (f32)ABS(dy2);

	du1_step = 0, dv1_step = 0;
	if (dy1) du1_step = du1 / (f32)ABS(dy1);
	if (dy1) dv1_step = dv1 / (f32)ABS(dy1);
	if (dy1) dw1_step = dw1 / (f32)ABS(dy1);

	if (dy1)
	{
		for (i32 i = y2; i <= y3; i++)
		{
			i32 ax = x2 + (i32)((f32)(i - y2) * dax_step);
			i32 bx = x1 + (i32)((f32)(i - y1) * dbx_step);

			f32 tex_su = u2 + (f32)(i - y2) * du1_step;
			f32 tex_sv = v2 + (f32)(i - y2) * dv1_step;
			f32 tex_sw = w2 + (f32)(i - y2) * dw1_step;

			f32 tex_eu = u1 + (f32)(i - y1) * du2_step;
			f32 tex_ev = v1 + (f32)(i - y1) * dv2_step;
			f32 tex_ew = w1 + (f32)(i - y1) * dw2_step;

			if (ax > bx)
			{
				SwapI32(&ax, &bx);
				SwapF32(&tex_su, &tex_eu);
				SwapF32(&tex_sv, &tex_ev);
				SwapF32(&tex_sw, &tex_ew);
			}

			tex_u = tex_su;
			tex_v = tex_sv;
			tex_w = tex_sw;

			f32 tstep = 1.0f / ((f32)(bx - ax));
			f32 t = 0.0f;

			for (i32 j = ax; j < bx; j++)
			{
				tex_u = (1.0f - t) * tex_su + t * tex_eu;
				tex_v = (1.0f - t) * tex_sv + t * tex_ev;
				tex_w = (1.0f - t) * tex_sw + t * tex_ew;
				
				if (depth_buffer && tex_w > depth_buffer[i*bitBuff->width + j])
				{
					color_ = SampleTexture(img, tex_u / tex_w, tex_v / tex_w);
					//i32 color_ = MakeColor(color.a, color.r, color.g, color.b);
					PlatformDrawPixel(bitBuff, j, i, color_);
					depth_buffer[i*bitBuff->width + j] = tex_w;
				} else {
					//PlatformDrawPixel(bitBuff, j, i, 0xFFFFFFFF);
				}
				t += tstep;
			}
		}	
	}	
	return 0;
}

static i32 PlatformFillRect(PlatformBitBuffer *bitBuff, i32 left, i32 top, i32 right, i32 bottom, i32 color)
{
    for (i32 y = top; y < bottom; y++)
    {
        for (i32 x = left; x < right; x++)
        {
            PlatformDrawPixel(bitBuff, x, y, color);
        }
    }
    return 0;
}

static i32 FillPlatformBitBuffer(PlatformBitBuffer *bitBuff, i32 color)
{
    return PlatformFillRect(bitBuff, 0, 0,
        bitBuff->width,
        bitBuff->height, color);
}

static void ProcessCommandBuffer_Software(MemoryArena *arena, PlatformBitBuffer *bitBuff, CommandBuffer *cmdBuff, PlatformWorkQueue *queue)
{
    TempMemory temp = BeginTempMemory(arena);
    
    f32 *depth_buffer = ArenaPushArrayNoZero(arena, bitBuff->width*bitBuff->height, f32);
    for (int i = 0; i < bitBuff->width*bitBuff->height; i++)
    {
    	depth_buffer[i] = 10000.0f;
    }
	//Mat4 proj_mat4 = MakeProjectionMat4(90.0f, 1, bitBuff->width, bitBuff->height, 0.01f, 1000.0f);
    Mat4 proj_mat = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    
    uptr *verts = 0;
    i32 *strides = 0;
    
    for (u32 offset = 0; offset < cmdBuff->used;)
    {
        CommandHeader *header = (CommandHeader*)(cmdBuff->base_memory + offset);
        offset += sizeof(*header);
       	
        switch (header->command_type)
        {
            case COMMAND_TYPE_CLEAR:
            {
                Command_Clear *cmd = (Command_Clear*)(cmdBuff->base_memory + offset);
                FillPlatformBitBuffer(bitBuff, MakeColor(255, (i32)(cmd->color.r*255.0f), (i32)(cmd->color.g*255.0f), (i32)(cmd->color.b*255.0f)));
                offset += sizeof(*cmd);
            } break;

            case COMMAND_TYPE_SET_TRANSFORM:
            {
                Command_SetTransform *cmd = (Command_SetTransform*)(cmdBuff->base_memory + offset);
                proj_mat = cmd->transform;
                offset += sizeof(*cmd);
            } break;
            
            case COMMAND_TYPE_SET_VERTICES:
            {
                Command_SetVertices *cmd = (Command_SetVertices*)(cmdBuff->base_memory + offset);
                verts = cmd->vertices;
                strides = cmd->strides;
                offset += sizeof(*cmd);
            } break;
            
            case COMMAND_TYPE_RECTANGLE:
            {
                Command_Rectangle *cmd = (Command_Rectangle*)(cmdBuff->base_memory + offset);
                v4 origin = MulMat4V4(proj_mat, V4(cmd->origin.x, cmd->origin.y, 0, 1));
                v4 x_axis = MulMat4V4(proj_mat, V4(cmd->x_axis.x, cmd->x_axis.y, 0, 0));
                v4 y_axis = MulMat4V4(proj_mat, V4(cmd->y_axis.x, cmd->y_axis.y, 0, 0));
                // DrawSimpleRectangle(bitBuff, min.xy, max.xy, cmd->color);
                DrawRectangleSlowly(bitBuff, origin.xy, x_axis.xy, y_axis.xy, cmd->color, cmd->texture, 0, 0, 0, 0);
                offset += sizeof(*cmd);
            } break;
            
            case COMMAND_TYPE_COORD_SYSTEM:
            {
                Command_Coord_System *cmd = (Command_Coord_System*)(cmdBuff->base_memory + offset);
                DrawRectangleSlowly(bitBuff, cmd->origin, cmd->x_axis, cmd->y_axis, cmd->color, cmd->texture, cmd->normal_map, cmd->top, cmd->middle, cmd->bottom);
                offset += sizeof(*cmd);
            } break;
            
            case COMMAND_TYPE_TRIANGLE:
            {
                Command_Triangle *cmd = (Command_Triangle*)(cmdBuff->base_memory + offset);
#if 1 // TODO: add a flag or confition for multithreading?
                newTextureTriangle(bitBuff, cmd->points[0], cmd->points[1], cmd->points[2],
                                    cmd->tex_points[0], cmd->tex_points[1], cmd->tex_points[2],
                                    cmd->tex, depth_buffer, cmd->color,
                                    0, 0, bitBuff->width, bitBuff->height);
#else
                const i32 tiles_per_col = 4;
                const i32 tiles_per_row = 3;
                TriangleRenderWork work[tiles_per_col*tiles_per_row];
                i32 y_min = 0;
                i32 y_step = bitBuff->height / tiles_per_row;
                i32 x_min;
                i32 x_step = bitBuff->width / tiles_per_col;
                for (i32 i = 0; i < tiles_per_row; i++)
                {
                    x_min = 0;
                    for (i32 j = 0; j < tiles_per_col; j++)
                    {
                        work[i*tiles_per_col + j].bitBuff = bitBuff;
                        work[i*tiles_per_col + j].depth_buffer = depth_buffer;
                        work[i*tiles_per_col + j].cmd = cmd;
                        work[i*tiles_per_col + j].x_min = x_min;
                        work[i*tiles_per_col + j].y_min = y_min;
                        work[i*tiles_per_col + j].x_max = x_min + x_step;
                        work[i*tiles_per_col + j].y_max = y_min + y_step;
                        W32AddWorkEntry(queue, DoTriangleRenderWork, &work[i*tiles_per_col + j]);
                        x_min += x_step;
                    }
                    y_min += y_step;
                }
                
                
                W32CompleteAllWork(queue); // synchronize now to avoid depth buffer race condition
#endif
                offset += sizeof(*cmd);
            } break;
            /*
            case COMMAND_TYPE_INIT_TEXTURE:
            {
                Command_InitTexture *cmd = (Command_InitTexture*)(cmdBuff->base_memory + offset);
                offset += sizeof(*cmd);
            } break;*/
            
            default: INVALID_CODE_PATH; break;
        }
    }

    cmdBuff->used = 0;
    
    EndTempMemory(temp);
}

