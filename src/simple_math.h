/*
simple_math.h
2023-09-25, onion
*/


#include <float.h> // for FLT_MAX

#ifdef USING_SIMD_SSE
# include <xmmintrin.h> // SIMD / Intel Intrinsics
#endif

#ifdef USING_SIMD_NEON
# include <arm_neon.h>
#endif

#ifdef __wasm_simd128__
# define USING_SIMD_WASM 1
#endif

#ifdef USING_SIMD_WASM
# include <wasm_simd128.h>
#endif

#ifndef USING_SIMD_WASM
# include <math.h>
#endif


#define PI32 3.14159265359f


f32 SafeDivide0(f32 left, f32 right)
{
    if (right == 0.0f) // TODO: add epsilon?
    {
        return 0.0f;
    }
    return left / right;
}

typedef union
{
    struct
    {
        i32 x;
        i32 y;
        i32 z;
    };
    struct
    {
        i32 v0;
        i32 v1;
        i32 v2;
    };
    struct
    {
        i32 p1;
        i32 p2;
        i32 p3;
    };
    i32 elem[3];
} v3i;
typedef v3i Vec3i;

static v3i V3i(i32 x, i32 y, i32 z)
{
    v3i result;
    result.x = x;
    result.y = y;
    result.z = z;
    return result;
}

typedef union
{
    struct
    {
        f32 x;
        f32 y;
    };
    struct
    {
        f32 u;
        f32 v;
    };
    struct
    {
        f32 width;
        f32 height;
    };
    f32 elem[2];
} v2;
typedef v2 Vec2;
typedef union
{
    struct
    {
        i32 x;
        i32 y;
    };
    struct
    {
        i32 u;
        i32 v;
    };
    struct
    {
        i32 width;
        i32 height;
    };
    i32 elem[2];
} v2i;

static v2i V2i(i32 x, i32 y)
{
    v2i result;
    result.x = x;
    result.y = y;
    return result;
}

typedef union
{
    struct
    {
        u32 x;
        u32 y;
    };
    struct
    {
        u32 u;
        u32 v;
    };
    struct
    {
        u32 width;
        u32 height;
    };
    u32 elem[2];
} v2u;

typedef union
{
    struct
    {
        f32 x;
        f32 y;
        f32 z;
    };
    struct
    {
        f32 u;
        f32 v;
        f32 w;
    };
    struct
    {
        f32 r;
        f32 g;
        f32 b;
    };
    struct
    {
        v2 xy;
        f32 _pad;
    };
    f32 elem[3];
} v3;
typedef v3 Vec3;

typedef union
{
    struct
    {
        u32 x;
        u32 y;
        u32 z;
    };
    struct
    {
        u32 u;
        u32 v;
        u32 w;
    };
    struct
    {
        u32 r;
        u32 g;
        u32 b;
    };
    u32 elem[3];
} v3u;

typedef union
{
    struct
    {
        f32 x;
        f32 y;
        f32 z;
        f32 w;
    };
    struct
    {
        f32 r;
        f32 g;
        f32 b;
        f32 a;
    };
    struct
    {
        v2 xy;
        f32 _pad00;
        f32 _pad01;
    };
    struct
    {
        v3 xyz;
        f32 _pad0;
    };
    struct
    {
        v3 rgb;
        f32 _pad1;
    };
    f32 elem[4];
    
#if 0
    __m128 simd;
#endif
} Vec4;
typedef Vec4 v4;

// NOTE: matrices use column-major order
typedef union
{
    struct
    {
        v4 col[4];
    };
    f32 elem[4][4];
} Mat4;
typedef Mat4 mat4;

static v2 V2(f32 x, f32 y)
{
    v2 result;
    result.x = x;
    result.y = y;
    return result;
}
static v3 V3(f32 x, f32 y, f32 z)
{
    v3 result;
    result.x = x;
    result.y = y;
    result.z = z;
    return result;
}
static v4 V4(f32 x, f32 y, f32 z, f32 w)
{
    v4 result;
    result.x = x;
    result.y = y;
    result.z = z;
    result.w = w;
    return result;
}


static v3 CrossProdV3(v3 left, v3 right)
{
    v3 res;
    res.x = left.y*right.z - left.z*right.y;
    res.y = left.z*right.x - left.x*right.z;
    res.z = left.x*right.y - left.y*right.x;
    return res;
}

static v2 HadamardV2(v2 left, v2 right)
{
    v2 res;
    res.x = left.x*right.x;
    res.y = left.y*right.y;
    return res;
}
static v2i HadamardV2i(v2i left, v2i right)
{
    v2i res;
    res.x = left.x*right.x;
    res.y = left.y*right.y;
    return res;
}
static v3 HadamardV3(v3 vec1, v3 vec2)
{
    v3 res;
    res.x = vec1.x*vec2.x;
    res.y = vec1.y*vec2.y;
    res.z = vec1.z*vec2.z;
    return res;
}
static v4 HadamardV4(v4 vec1, v4 vec2)
{
    v4 res;
    res.x = vec1.x*vec2.x;
    res.y = vec1.y*vec2.y;
    res.z = vec1.z*vec2.z;
    res.w = vec1.w*vec2.w;
    return res;
}

// alternative name: Inner Product
static f32 DotProdV2(v2 left, v2 right)
{
    return left.x*right.x + left.y*right.y;
}
static f32 DotProdV3(v3 left, v3 right)
{
    return left.x*right.x + left.y*right.y + left.z*right.z;
}
static f32 DotProdV4(v4 left, v4 right)
{
    return left.x*right.x + left.y*right.y + left.z*right.z + left.w*right.w;
}

static i32 Sign(i32 i)
{
    i32 result = (i > 0) ? 1 : -1;
    return result;
}

static f32 AbsoluteValue(f32 f)
{
#ifdef USING_SIMD_WASM
    f32 result = ABS(f); // no math.h in wasm
#else
    f32 result = (f32)fabs(f);
#endif
    return result;
}

static f32 SquareRoot(f32 f)
{
#ifdef USING_SIMD_WASM
    v128_t v = wasm_f32x4_splat(f);
    v128_t s = wasm_f32x4_sqrt(v);
    f32 result = wasm_f32x4_extract_lane(s, 0);
#else
    f32 result = sqrtf(f);
#endif
    return result;
}

static f32 LengthSqV2(v2 v)
{
    f32 result = DotProdV2(v, v);
    return result;
}
static f32 LengthSqV3(v3 v)
{
    f32 result = DotProdV3(v, v);
    return result;
}
static f32 LengthSqV4(v4 v)
{
    f32 result = DotProdV4(v, v);
    return result;
}

static f32 LengthV2(v2 v)
{
    f32 result = SquareRoot(LengthSqV2(v));
    return result;
}
static f32 LengthV3(v3 v)
{
    f32 result = SquareRoot(LengthSqV3(v));
    return result;
}
static f32 LengthV4(v4 v)
{
    f32 result = SquareRoot(LengthSqV4(v));
    return result;
}

static v2 ScaleV2(v2 a, f32 s)
{
    v2 result = V2(a.x*s, a.y*s);
    return result;
}
static v3 ScaleV3(v3 a, f32 s)
{
    v3 result = V3(a.x*s, a.y*s, a.z*s);
    return result;
}

static v4 ScaleV4(v4 a, f32 s)
{
    v4 result = V4(a.x*s, a.y*s, a.z*s, a.w*s);
    return result;
}

// NOTE: Normalize Or Zero
static v2 NozV2(v2 v)
{
	v2 result = {};
	f32 length = LengthV2(v);
	if (length)
	{
		// result = v / length;
		result = ScaleV2(v, 1.0f / length);
	}
	return result;
}
static v3 NozV3(v3 v)
{
	v3 result = {};
	f32 length = LengthV3(v);
	if (length)
	{
		result = ScaleV3(v, 1.0f / length);
	}
	return result;
}
static v4 NozV4(v4 v)
{
	v4 result = {};
	f32 length = LengthV4(v);
	if (length)
	{
		result = ScaleV4(v, 1.0f / length);
	}
	return result;
}

static v4 MulMat4V4(Mat4 mat, v4 vec)
{
    v4 res = {};

    for (u32 col = 0; col < 4; col++)
    {
        for (u32 row = 0; row < 4; row++)
        {
            res.elem[row] += mat.elem[col][row]*vec.elem[col];
        }
    }

    return res;
}

static v4 MulV4Mat4(v4 vec, Mat4 mat)
{
    v4 res = {};
#if 1
    for (u32 col = 0; col < 4; col++)
    {
        for (u32 row = 0; row < 4; row++)
        {
            res.elem[col] += mat.elem[col][row]*vec.elem[row];
        }
    }
#else
    res.simd = _mm_mul_ps(_mm_shuffle_ps(vec.simd, vec.simd, 0x00), mat.col[0].simd);
    res.simd = _mm_add_ps(res.simd, _mm_mul_ps(_mm_shuffle_ps(vec.simd, vec.simd, 0x55), mat.col[1].simd));
    res.simd = _mm_add_ps(res.simd, _mm_mul_ps(_mm_shuffle_ps(vec.simd, vec.simd, 0xaa), mat.col[2].simd));
    res.simd = _mm_add_ps(res.simd, _mm_mul_ps(_mm_shuffle_ps(vec.simd, vec.simd, 0xff), mat.col[3].simd));
#endif
    return res;
}

static Mat4 MulMat4Mat4(Mat4 left, Mat4 right)
{
    Mat4 res;
#if 1
    for (u32 i = 0; i < 4; i++)
    {
        for (u32 j = 0; j < 4; j++)
        {
            res.elem[j][i] = 0;
            for (u32 k = 0; k < 4; k++)
            {
            	res.elem[j][i] += left.elem[k][i]*right.elem[j][k];
            }
        }
    }
#else
	res.col[0] = left * right.col[0];
    res.col[1] = left * right.col[1];
    res.col[2] = left * right.col[2];
    res.col[3] = left * right.col[3];
#endif
	return res;
}

f32 Cos(f32 angle_rad)
{
#ifdef USING_SIMD_WASM
    f32 result = __builtin_cosf(angle_rad);
#else
    f32 result = cosf(angle_rad);
#endif
    return result;
}

f32 Sin(f32 angle_rad)
{
#ifdef USING_SIMD_WASM
    f32 result = __builtin_sinf(angle_rad);
#else
    f32 result = sinf(angle_rad);
#endif
    return result;
}

Mat4 MakeXRotMat4(f32 angle_rad)
{
	Mat4 res = {};
	res.elem[1][1] =  Cos(angle_rad);
	res.elem[2][1] = -Sin(angle_rad);
	res.elem[1][2] =  Sin(angle_rad);
	res.elem[2][2] =  Cos(angle_rad);

	res.elem[0][0] = 1.0f;
	res.elem[3][3] = 1.0f;
	return res;
}

Mat4 MakeYRotMat4(f32 angle_rad)
{
	Mat4 res = {};
	res.elem[0][0] =  Cos(angle_rad);
	res.elem[2][0] =  Sin(angle_rad);
	res.elem[0][2] = -Sin(angle_rad);
	res.elem[2][2] =  Cos(angle_rad);

	res.elem[1][1] = 1.0f;
	res.elem[3][3] = 1.0f;
	return res;
}

Mat4 MakeZRotMat4(f32 angle_rad)
{
	Mat4 res = {};
	res.elem[0][0] =  Cos(angle_rad);
	res.elem[1][0] = -Sin(angle_rad);
	res.elem[0][1] =  Sin(angle_rad);
	res.elem[1][1] =  Cos(angle_rad);

	res.elem[2][2] = 1.0f;
	res.elem[3][3] = 1.0f;
	return res;
}

Mat4 MakeTranslationMat4(v3 v)
{
	Mat4 res = {};
	res.elem[0][0] = 1.0f;
	res.elem[1][1] = 1.0f;
	res.elem[2][2] = 1.0f;
	res.elem[0][3] = v.x;
	res.elem[1][3] = v.y;
	res.elem[2][3] = v.z;
	res.elem[3][3] = 1.0f;
	return res;
}


Mat4 MakeScaleMat4(v3 v)
{
	Mat4 res = {};
	res.elem[0][0] = v.x;
	res.elem[1][1] = v.y;
	res.elem[2][2] = v.z;
	res.elem[3][3] = 1.0f;
	return res;
}

static v2 SubV2(v2 a, v2 b)
{
    v2 result = V2(a.x-b.x, a.y-b.y);
    return result;
}
static v3 SubV3(v3 a, v3 b)
{
    v3 result = V3(a.x-b.x, a.y-b.y, a.z-b.z);
    return result;
}
static v4 SubV4(v4 a, v4 b)
{
    v4 result = V4(a.x-b.x, a.y-b.y, a.z-b.z, a.w-b.w);
    return result;
}

static v2 AddV2(v2 a, v2 b)
{
    v2 result = V2(a.x+b.x, a.y+b.y);
    return result;
}
static v3 AddV3(v3 a, v3 b)
{
    v3 result = V3(a.x+b.x, a.y+b.y, a.z+b.z);
    return result;
}
static v4 AddV4(v4 a, v4 b)
{
    v4 result = V4(a.x+b.x, a.y+b.y, a.z+b.z, a.w+b.w);
    return result;
}


static Mat4 MakePointAtMat4(v3 pos, v3 target, v3 up)
{
    Mat4 res = {};
    
    v3 new_forward = NozV3(SubV3(target, pos));
    
    v3 a = ScaleV3(new_forward, DotProdV3(up, new_forward));
    v3 new_up = NozV3(SubV3(up, a));
    
    v3 new_right = CrossProdV3(new_up, new_forward);
    
    res.elem[0][0] = new_right.x;
    res.elem[1][0] = new_right.y;
    res.elem[2][0] = new_right.z;
    res.elem[0][1] = new_up.x;
    res.elem[1][1] = new_up.y;
    res.elem[2][1] = new_up.z;
    res.elem[0][2] = new_forward.x;
    res.elem[1][2] = new_forward.y;
    res.elem[2][2] = new_forward.z;
    res.elem[0][3] = pos.x;
    res.elem[1][3] = pos.y;
    res.elem[2][3] = pos.z;
    res.elem[3][3] = 1;
    return res;
}

// NOTE: only works for rotation or translation matrices
static Mat4 QuickInverseMat4(Mat4 m)
{
    Mat4 res = {};
    res.elem[0][0] = m.elem[0][0];
    res.elem[1][0] = m.elem[1][0];
    res.elem[2][0] = m.elem[2][0];
    res.elem[3][0] = 0.0f;
    res.elem[0][1] = m.elem[0][1];
    res.elem[1][1] = m.elem[1][1];
    res.elem[2][1] = m.elem[2][1];
    res.elem[3][1] = 0.0f;
    res.elem[0][2] = m.elem[0][2];
    res.elem[1][2] = m.elem[1][2];
    res.elem[2][2] = m.elem[2][2];
    res.elem[3][2] = 0.0f;
    res.elem[0][3] = -(m.elem[0][3]*res.elem[0][0] + m.elem[1][3]*res.elem[0][1] + m.elem[2][3]*res.elem[0][2]);
    res.elem[1][3] = -(m.elem[0][3]*res.elem[1][0] + m.elem[1][3]*res.elem[1][1] + m.elem[2][3]*res.elem[1][2]);
    res.elem[2][3] = -(m.elem[0][3]*res.elem[2][0] + m.elem[1][3]*res.elem[2][1] + m.elem[2][3]*res.elem[2][2]);
    res.elem[3][3] = 1.0f;
    return res;
}

static f32 Tan(f32 angle_rad)
{
#ifdef USING_SIMD_WASM
    f32 result = __builtin_tanf(angle_rad);
#else
    f32 result = tanf(angle_rad);
#endif
    return result;
}

static Mat4 MakeProjectionMat4(f32 fov, int is_fov_vertical, int screen_width, int screen_height, f32 z_near, f32 z_far)
{
    Mat4 res = {};
    f32 f = 1/Tan(fov*PI32/180*0.5f);
    f32 q = z_far/(z_far-z_near);
    f32 aspect_ratio;

    if (is_fov_vertical != 0)
    {
        aspect_ratio = (float)screen_height / screen_width;
        res.elem[0][0] = aspect_ratio*f;
        res.elem[1][1] = f;
    } else {
        aspect_ratio = (float)screen_width / screen_height;
        res.elem[0][0] = f;
        res.elem[1][1] = aspect_ratio*f;
    }
    
    res.elem[2][2] = q;
    res.elem[3][2] = 1.0f;
    res.elem[2][3] = -q*z_near;
    return res;
}

static void PlaneVectorIntersection(v3 plane_normal, v3 plane_point, v3 line_start, v3 line_end, v3 *output, f32 *t)
{
    v3 normalized_plane_normal = NozV3(plane_normal);
    f32 plane_d = -DotProdV3(normalized_plane_normal, plane_point);
    f32 ad = DotProdV3(line_start, normalized_plane_normal);
    f32 bd = DotProdV3(line_end, normalized_plane_normal);
    *t = (-plane_d - ad) / (bd - ad);
    v3 start_to_end = SubV3(line_end, line_start);
    v3 line_to_intersect = ScaleV3(start_to_end, (*t));
    *output = AddV3(line_start, line_to_intersect);
}
static f32 dist(v3 plane_normal, v3 plane_point, v3 v)
{
    f32 result = (plane_normal.x * v.x + plane_normal.y * v.y + plane_normal.z * v.z - DotProdV3(plane_normal, plane_point));
    return result;
}
// Returns the number of newly formed triangles
static int ClipAgainstPlane(v3 plane_normal, v3 plane_point, v3 *points, int *points_count, v3 *tex_points, int *tex_points_count,
						int *in_tri, int *in_tex,
						int *out_tri1, int *out_tex1,
						int *out_tri2, int *out_tex2)
{
	plane_normal = NozV3(plane_normal);

	// Create two temporary storage arrays to classify points either side of plane
	// If distance sign is positive, point lies on "inside" of plane
	int inside_points[3];      int nInsidePointCount = 0;
	int outside_points[3];     int nOutsidePointCount = 0;
	int inside_tex_points[3];  int nInsideTexPointCount = 0;
	int outside_tex_points[3]; int nOutsideTexPointCount = 0;

	// Get signed distance of each point in triangle to plane
	f32 d0 = dist(plane_normal, plane_point, points[in_tri[0]]);
	f32 d1 = dist(plane_normal, plane_point, points[in_tri[1]]);
	f32 d2 = dist(plane_normal, plane_point, points[in_tri[2]]);

	if (d0 >= 0)
	{
		inside_points[nInsidePointCount++] = in_tri[0]; inside_tex_points[nInsideTexPointCount++] = in_tex[0];
	} else {
		outside_points[nOutsidePointCount++] = in_tri[0]; outside_tex_points[nOutsideTexPointCount++] = in_tex[0];
	}
	if (d1 >= 0)
	{
		inside_points[nInsidePointCount++] = in_tri[1]; inside_tex_points[nInsideTexPointCount++] = in_tex[1];
	} else {
		outside_points[nOutsidePointCount++] = in_tri[1]; outside_tex_points[nOutsideTexPointCount++] = in_tex[1];
	}
	if (d2 >= 0)
	{
		inside_points[nInsidePointCount++] = in_tri[2]; inside_tex_points[nInsideTexPointCount++] = in_tex[2];
	} else {
		outside_points[nOutsidePointCount++] = in_tri[2]; outside_tex_points[nOutsideTexPointCount++] = in_tex[2];
	}
	
	f32 t;

	if (nInsidePointCount == 0)
	{
		return 0;
	}

	// TODO: DO SOMETHING ABOUT THE CLIPPING screwing up texture coordinates
	//if (1) // Essentially disables clipping
	if (nInsidePointCount == 3)
	{
		// All points lie on the inside of plane, so do nothing
		// and allow the triangle to simply pass through
		out_tri1[0] = in_tri[0];
		out_tri1[1] = in_tri[1];
		out_tri1[2] = in_tri[2];
		
		out_tex1[0] = in_tex[0];
		out_tex1[1] = in_tex[1];
		out_tex1[2] = in_tex[2];

		return 1;
	}

	if (nInsidePointCount == 1 && nOutsidePointCount == 2)
	{
		// form a triangle
		out_tri1[0] = inside_points[0];
		out_tex1[0] = inside_tex_points[0];

		v3 np1;
		v3 np2;
		v3 ntp1;
		v3 ntp2;
		
		PlaneVectorIntersection(plane_normal, plane_point, points[inside_points[0]], points[outside_points[0]], &np1, &t);
		//t /= np1.z;
		ntp1.u = t * (tex_points[outside_tex_points[0]].x - tex_points[inside_tex_points[0]].x) + tex_points[inside_tex_points[0]].x;
		ntp1.v = t * (tex_points[outside_tex_points[0]].y - tex_points[inside_tex_points[0]].y) + tex_points[inside_tex_points[0]].y;
		ntp1.w = t * (tex_points[outside_tex_points[0]].z - tex_points[inside_tex_points[0]].z) + tex_points[inside_tex_points[0]].z;
		//ntp1.w /= np1.z;
		out_tex1[1] = *tex_points_count;
		tex_points[*tex_points_count] = (ntp1);
		*tex_points_count = *tex_points_count + 1;
		
		PlaneVectorIntersection(plane_normal, plane_point, points[inside_points[0]], points[outside_points[1]], &np2, &t);
		//t /= np2.z;
		ntp2.u = t * (tex_points[outside_tex_points[1]].x - tex_points[inside_tex_points[0]].x) + tex_points[inside_tex_points[0]].x;
		ntp2.v = t * (tex_points[outside_tex_points[1]].y - tex_points[inside_tex_points[0]].y) + tex_points[inside_tex_points[0]].y;
		ntp2.w = t * (tex_points[outside_tex_points[1]].z - tex_points[inside_tex_points[0]].z) + tex_points[inside_tex_points[0]].z;
		//ntp2.w /= np2.z;
		out_tex1[2] = *tex_points_count;
		tex_points[*tex_points_count] = (ntp2);
		*tex_points_count = *tex_points_count + 1;
		
		out_tri1[1] = *points_count;
		points[*points_count] = np1;
		*points_count = *points_count + 1;
		out_tri1[2] = *points_count;
		points[*points_count] = np2;
		*points_count = *points_count + 1;
		
		//int tmp = out_tri1[1];
		//out_tri1[1] = out_tri1[2];
		//out_tri1[2] = tmp;

		return 1;
	}

	if (nInsidePointCount == 2 && nOutsidePointCount == 1)
	{
		// form a quad
		Vec3 np1;
		Vec3 np2;
		Vec3 ntp1;
		Vec3 ntp2;

		out_tri1[0] = inside_points[0];
		out_tri1[1] = inside_points[1];
		out_tex1[0] = inside_tex_points[0];
		out_tex1[1] = inside_tex_points[1];
		
		PlaneVectorIntersection(plane_normal, plane_point, points[inside_points[0]], points[outside_points[0]], &np1, &t);
		//t /= np1.z;
		ntp1.u = t * (tex_points[outside_tex_points[0]].x - tex_points[inside_tex_points[0]].x) + tex_points[inside_tex_points[0]].x;
		ntp1.v = t * (tex_points[outside_tex_points[0]].y - tex_points[inside_tex_points[0]].y) + tex_points[inside_tex_points[0]].y;
		ntp1.w = t * (tex_points[outside_tex_points[0]].z - tex_points[inside_tex_points[0]].z) + tex_points[inside_tex_points[0]].z;
		//ntp1.u /= np1.z;
		//ntp1.v /= np1.z;
		//ntp1.w /= np1.z;
		out_tex1[2] = *tex_points_count;
		tex_points[*tex_points_count] = (ntp1);
		*tex_points_count = *tex_points_count + 1;
		
		out_tri1[2] = *points_count;
		points[*points_count] = np1;
		*points_count = *points_count + 1;

		out_tri2[0] = inside_points[1];
		out_tex2[0] = inside_tex_points[1];
		out_tri2[1] = out_tri1[2];
		out_tex2[1] = out_tex1[2];
		PlaneVectorIntersection(plane_normal, plane_point, points[inside_points[1]], points[outside_points[0]], &np2, &t);
		//t /= np2.z;
		ntp2.u = t * (tex_points[outside_tex_points[0]].u - tex_points[inside_tex_points[1]].u) + tex_points[inside_tex_points[1]].u;
		ntp2.v = t * (tex_points[outside_tex_points[0]].v - tex_points[inside_tex_points[1]].v) + tex_points[inside_tex_points[1]].v;
		ntp2.w = t * (tex_points[outside_tex_points[0]].w - tex_points[inside_tex_points[1]].w) + tex_points[inside_tex_points[1]].w;
		//ntp2.u /= np2.z;
		//ntp2.v /= np2.z;
		//ntp2.w /= np2.z;
		out_tex2[2] = *tex_points_count;
		tex_points[*tex_points_count] = (ntp2);
		*tex_points_count = *tex_points_count + 1;
		
		out_tri2[2] = *points_count;
		points[*points_count] = np2;
		*points_count = *points_count + 1;
		
		//int xd1=0;
		//int xd2=1;
		//int tmp = out_tri2[xd2];
		//out_tri2[xd2] = out_tri2[xd1];
		//out_tri2[xd1] = tmp;
		//int tmp2 = out_tex2[xd2];
		//out_tex2[xd2] = out_tex2[xd1];
		//out_tex2[xd1] = tmp2;

		return 2;
	}
	return -1;
}

static i32 RoundF32ToI32(f32 f)
{
#ifdef USING_SIMD_WASM
    // f32 result = __builtin_roundf(f);
    i32 result = (i32)(f+0.5f);
#else
    i32 result = (i32)roundf(f);
#endif
    return result;
}
static u32 RoundF32ToU32(f32 f)
{
#ifdef USING_SIMD_WASM
    u32 result = (i32)(f+0.5f);
#else
    u32 result = (u32)roundf(f);
#endif
    return result;
}

static u32 RGBAVec4ToU32(v4 v)
{
    u32 res = (RoundF32ToU32(v.a) << 24) |
              (RoundF32ToU32(v.b) << 16) |
              (RoundF32ToU32(v.g) << 8)  |
              (RoundF32ToU32(v.r) << 0);
    return res;
}
static u32 BGRAVec4ToU32(Vec4 v)
{
    u32 res = (RoundF32ToU32(v.a) << 24) |
              (RoundF32ToU32(v.r) << 16) |
              (RoundF32ToU32(v.g) << 8)  |
              (RoundF32ToU32(v.b) << 0);
    return res;
}
static v4 BGRAU32ToV4(u32 u)
{
    v4 res;
    res.a = (f32)((u >> 24) & 0xff);
    res.r = (f32)((u >> 16) & 0xff);
    res.g = (f32)((u >> 8 ) & 0xff);
    res.b = (f32)((u >> 0 ) & 0xff);
    return res;
}

static f32 Square(f32 f)
{
    f32 result = f*f;
    return result;
}



static v2 LerpV2(v2 a, v2 b, f32 t)
{
    v2 scaled_a = ScaleV2(a, 1.0f-t);
    v2 scaled_b = ScaleV2(b, t);
    v2 result = AddV2(scaled_a, scaled_b);
	return result;
}
static v3 LerpV3(v3 a, v3 b, f32 t)
{
    v3 scaled_a = ScaleV3(a, 1.0f-t);
    v3 scaled_b = ScaleV3(b, t);
    v3 result = AddV3(scaled_a, scaled_b);
	return result;
}
static v4 LerpV4(v4 a, v4 b, f32 t)
{
    v4 scaled_a = ScaleV4(a, 1.0f-t);
    v4 scaled_b = ScaleV4(b, t);
    v4 result = AddV4(scaled_a, scaled_b);
	return result;
}

// NOTE: for convertion between linear and sRGB spaces instead of powers 2.2 and 1/2.2 we use 2 and 1/2
// TODO: ^ replace approximation with accurate maths?
static v4 SRGB255ToLinear1(v4 color)
{
	v4 res;
	f32 inv255 = 1.0f / 255.0f;
	res.r = Square(inv255*color.r);
	res.g = Square(inv255*color.g);
	res.b = Square(inv255*color.b);
	res.a = inv255*color.a;
	return res;
}
static v4 Linear1ToSRGB255(v4 color)
{
	v4 res;
	f32 one255 = 255.0f;
	res.r = one255*SquareRoot(color.r);
	res.g = one255*SquareRoot(color.g);
	res.b = one255*SquareRoot(color.b);
	res.a = one255*color.a;
	return res;
}

/*
unsigned int Clamp(unsigned int v, unsigned int left, unsigned int right)
{
	unsigned int result = v;
	if (v < left)
	{
		result = left;
	}
	else if (v > right)
	{
		result = right;
	}
	return result;
}*/
static int Clamp(int v, int left, int right)
{
    int result = v;
    if (v < left)
    {
        result = left;
    }
    else if (v > right)
    {
        result = right;
    }
    return result;
}
static f32 Clamp01(f32 f)
{
    f32 result = MIN(MAX(0.0f, f), 1.0f);
    return result;
}

static i32 CeilF32ToI32(f32 f)
{
#ifdef USING_SIMD_WASM
    i32 result = __builtin_ceilf(f);
#else
    i32 result = (i32)ceilf(f);
#endif
    return result;
}

static i32 FloorF32ToI32(f32 f)
{
#ifdef USING_SIMD_WASM
    i32 result = __builtin_floorf(f);
#else
    i32 result = (i32)floorf(f);
#endif
    return result;
}
typedef struct rect2 rect2;
struct rect2
{
    v2 min;
    v2 max;
};
static v2 GetMinCornerRect2(rect2 r)
{
    v2 result = r.min;
    return result;
}
static v2 GetMaxCornerRect2(rect2 r)
{
    v2 result = r.max;
    return result;
}
static v2 GetCenterRect2(rect2 r)
{
    v2 sum = AddV2(r.min, r.max);
    v2 result = ScaleV2(sum, 0.5f);
    return result;
}
static rect2 Rect2MinMax(v2 min, v2 max)
{
    rect2 result;
    result.min = min;
    result.max = max;
    return result;
}
static rect2 Rect2MinDim(v2 min, v2 dim)
{
    rect2 result;
    result.min = min;
    result.max = AddV2(min,dim);
    return result;
}
static rect2 Rect2CenterHalfDim(v2 center, v2 half_dim)
{
    rect2 result;
    result.min = SubV2(center, half_dim);
    result.max = AddV2(center, half_dim);
    return result;
}
static rect2 AddRadiusToRect2(rect2 A, v2 Radius)
{
    rect2 result;
    result.min = SubV2(A.min, Radius);
    result.max = AddV2(A.max, Radius);
    return result;
}
static rect2 Rect2CenterDim(v2 center, v2 dim)
{
    v2 half_dim = ScaleV2(dim, 0.5f);
    rect2 result = Rect2CenterHalfDim(center, half_dim);
    return result;
}
static b32 IsInRect2(rect2 rect, v2 test)
{
    b32 result = ((test.x >= rect.min.x) &&
                  (test.y >= rect.min.y) &&
                  (test.x <  rect.max.x) &&
                  (test.y <  rect.max.y));
    
    return result;
}

typedef struct rect3 rect3;
struct rect3
{
    v3 min;
    v3 max;
};
static v3 GetMinCornerRect3(rect3 r)
{
    v3 result = r.min;
    return result;
}
static v3 GetMaxCornerRect3(rect3 r)
{
    v3 result = r.max;
    return result;
}
static v3 GetCenterRect3(rect3 r)
{
    v3 sum = AddV3(r.min, r.max);
    v3 result = ScaleV3(sum, 0.5f);
    return result;
}
static rect3 Rect3MinMax(v3 min, v3 max)
{
    rect3 result;
    result.min = min;
    result.max = max;
    return result;
}
static rect3 Rect3MinDim(v3 min, v3 dim)
{
    rect3 result;
    result.min = min;
    result.max = AddV3(min, dim);
    return result;
}
static rect3 Rect3CenterHalfDim(v3 center, v3 half_dim)
{
    rect3 result;
    result.min = SubV3(center, half_dim);
    result.max = AddV3(center, half_dim);
    return result;
}
static rect3 AddRadiusToRect3(rect3 A, v3 Radius)
{
    rect3 result;
    result.min = SubV3(A.min, Radius);
    result.max = AddV3(A.max, Radius);
    return result;
}
static rect3 Rect3CenterDim(v3 center, v3 dim)
{
    v3 half_dim = ScaleV3(dim, 0.5f);
    rect3 result = Rect3CenterHalfDim(center, half_dim);
    return result;
}
static b32 IsInRect3(rect3 rect, v3 test)
{
    b32 result = ((test.x >= rect.min.x) &&
                  (test.y >= rect.min.y) &&
                  (test.z >= rect.min.z) &&
                  (test.x <  rect.max.x) &&
                  (test.y <  rect.max.y) &&
                  (test.z <  rect.max.z));
    
    return result;
}

// TODO: check if this is correct
//static i32 Floor(f32 f)
//{
//	i32 result;
//	if(f >= 0.0f)
//	{
//		result = (i32)(f);
//	}
//	else
//	{
//		result = (i32)(f - 1.0f);
//	}
//	return result;
//}

static i32 TruncateF32ToI32(f32 f)
{
	i32 result = (i32)(f);
	return result;
}

static v2 Perp(v2 axis) // NOTE: perp means perpendicular, not perpetrator
{
	v2 result = {-axis.y, axis.x};
	return result;
}



/* UNUSED CODE
// c++ operator overloading
inline v2 operator+(v2 a, v2 b)
{
    v2 res;
    res.x = a.x + b.x;
    res.y = a.y + b.y;
    return res;
}
inline v2i operator+(v2i a, v2i b)
{
	v2i res;
	res.x = a.x + b.x;
	res.y = a.y + b.y;
	return res;
}
inline Vec3 operator+(Vec3 a, Vec3 b)
{
	Vec3 res;
	res.x = a.x + b.x;
	res.y = a.y + b.y;
	res.z = a.z + b.z;
	return res;
}
inline v4 operator+(v4 a, v4 b)
{
	// TODO: Add SIMD
	v4 res;
	res.x = a.x + b.x;
	res.y = a.y + b.y;
	res.z = a.z + b.z;
	res.w = a.w + b.w;
	return res;
}
inline v3 &operator+=(v3 &a, v3 b)
{
	a = a + b;
	return a;
}
inline v2 operator-(v2 a, v2 b)
{
	v2 res;
	res.x = a.x - b.x;
	res.y = a.y - b.y;
	return res;
}
inline v2i operator-(v2i a, v2i b)
{
	v2i res;
	res.x = a.x - b.x;
	res.y = a.y - b.y;
	return res;
}
inline Vec3 operator-(Vec3 a, Vec3 b)
{
	Vec3 res;
	res.x = a.x - b.x;
	res.y = a.y - b.y;
	res.z = a.z - b.z;
	return res;
}
inline Vec4 operator-(Vec4 a, Vec4 b)
{
	// TODO: Add SIMD
	Vec4 res;
	res.x = a.x - b.x;
	res.y = a.y - b.y;
	res.z = a.z - b.z;
	res.w = a.w - b.w;
	return res;
}
inline Vec2 operator-(Vec2 a)
{
	Vec2 res;
	res.x = -a.x;
	res.y = -a.y;
	return res;
}
inline v2i operator-(v2i a)
{
	v2i res;
	res.x = -a.x;
	res.y = -a.y;
	return res;
}
inline Vec3 operator-(Vec3 a)
{
	Vec3 res;
	res.x = -a.x;
	res.y = -a.y;
	res.z = -a.z;
	return res;
}
inline v4 operator-(v4 a)
{
	v4 res;
	res.x = -a.x;
	res.y = -a.y;
	res.z = -a.z;
	res.w = -a.w;
	return res;
}
v2 &operator+=(v2 &a, v2 b)
{
	a = a + b;
	return a;
}

v2 &operator-=(v2 &a, v2 b)
{
	a = a - b;
	return a;
}
v3 operator-=(v3 &a, v3 b)
{
	a = a - b;
	return a;
}
v2 operator*(v2 v, float f)
{
	v2 res;
	res.x = v.x * f;
	res.y = v.y * f;
	return res;
}
v2i operator*(v2i v, i32 f)
{
	v2i res;
	res.x = v.x * f;
	res.y = v.y * f;
	return res;
}
v3 operator*(v3 v, float f)
{
	v3 res;
	res.x = v.x * f;
	res.y = v.y * f;
	res.z = v.z * f;
	return res;
}
v4 operator*(v4 v, float f)
{
	v4 res;
	res.x = v.x * f;
	res.y = v.y * f;
	res.z = v.z * f;
	res.w = v.w * f;
	return res;
}
Vec2 operator*(float f, Vec2 v)
{
	return v * f;
}
v2i operator*(i32 f, v2i v)
{
	return v * f;
}
Vec3 operator*(float f, Vec3 v)
{
	return v * f;
}
Vec4 operator*(float f, Vec4 v)
{
	return v * f;
}
v2 &operator*=(v2 &a, f32 b)
{
	a = a * b;
	return a;
}
Vec3 &operator*=(Vec3 &a, float f)
{
	a = a * f;
	return a;
}
Vec2 operator/(Vec2 v, float f)
{
	Vec2 res;
	res.x = v.x / f;
	res.y = v.y / f;
	return res;
}
v2i operator/(v2i v, i32 f)
{
	v2i res;
	res.x = v.x / f;
	res.y = v.y / f;
	return res;
}
v3 operator/(v3 v, float f)
{
	v3 res;
	res.x = v.x / f;
	res.y = v.y / f;
	res.z = v.z / f;
	return res;
}
v4 operator/(v4 v, float f)
{
	v4 res;
	res.x = v.x / f;
	res.y = v.y / f;
	res.z = v.z / f;
	res.w = v.w / f;
	return res;
}
v2 &operator/=(v2 &a, f32 b)
{
	a = a / b;
	return a;
}
v3 &operator/=(v3 &a, f32 b)
{
	a = a / b;
	return a;
}
v4 &operator/=(v4 &a, f32 b)
{
	a = a / b;
	return a;
}
inline v4 operator*(v4 vec, Mat4 mat)
{
	v4 res = MulV4Mat4(vec, mat);
	return res;
}
v4 operator*(Mat4 mat, v4 vec)
{
    v4 res; // TODO: verify the calculations are correct?
    res.simd = _mm_mul_ps(_mm_shuffle_ps(vec.simd, vec.simd, 0x00), mat.col[0].simd);
    res.simd = _mm_add_ps(res.simd, _mm_mul_ps(_mm_shuffle_ps(vec.simd, vec.simd, 0x55), mat.col[1].simd));
    res.simd = _mm_add_ps(res.simd, _mm_mul_ps(_mm_shuffle_ps(vec.simd, vec.simd, 0xaa), mat.col[2].simd));
    res.simd = _mm_add_ps(res.simd, _mm_mul_ps(_mm_shuffle_ps(vec.simd, vec.simd, 0xff), mat.col[3].simd));
    return vec * mat;
}
Mat4 operator*(Mat4 left, Mat4 right)
{
    Mat4 res = MulMat4Mat4(left, right);
    return res;
}


// some row major matrix operations
void MultiplyVecMat4x4(float *v_in, float *mat, float *v_out)
{
	for (int col = 0; col < 4; col++)
	{
		v_out[col] = 0;
		for (int row = 0; row < 4; row++)
		{
			v_out[col] += mat[row*4+col]*v_in[row];
		}
	}
}
void InitPointAtMat4x4(float *m, Vec3 &pos, Vec3 &target, Vec3 &up)
{
	for (int i = 0; i < 16; i++)
	{
		m[i] = 0;
	}
	Vec3 new_forward;
	Vec3 a;
	Vec3 new_up;
	Vec3 new_right;
	
	new_forward = target - pos;
	Vec3Normalize(new_forward);
	
	a = new_forward * Vec3DotProd(up, new_forward);
	new_up = up - a;
	Vec3Normalize(new_up);
	
	new_right = Vec3CrossProd(new_up, new_forward);
	
	m[0] = new_right.x;
	m[1] = new_right.y;
	m[2] = new_right.z;
	m[4] = new_up.x;
	m[5] = new_up.y;
	m[6] = new_up.z;
	m[8] = new_forward.x;
	m[9] = new_forward.y;
	m[10] = new_forward.z;
	m[12] = pos.x;
	m[13] = pos.y;
	m[14] = pos.z;
	m[15] = 1;
}
void MultiplyMats4x4(float *m1, float *m2, float *out)
{
	for (int i = 0; i < 4; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			out[i*4+j] = 0;
			for (int k = 0; k < 4; k++)
			{
				out[i*4+j] += m1[i*4+k]*m2[k*4+j];
			}
		}
	}
}
void InitXRotMat4x4(float *m, float angle_rad)
{
	for (int i = 0; i < 16; i++)
	{
		m[i] = 0;
	}
	m[0] = 1;
	m[5] =  cosf(angle_rad);
	m[6] = -sinf(angle_rad);
	m[9] =  sinf(angle_rad);
	m[10] = cosf(angle_rad);
	m[15] = 1;
}
void InitYRotMat4x4(float *m, float angle_rad)
{
	for (int i = 0; i < 16; i++)
	{
		m[i] = 0;
	}
	m[0] =  cosf(angle_rad);
	m[2] =  sinf(angle_rad);
	m[5] =  1;
	m[8] = -sinf(angle_rad);
	m[10] = cosf(angle_rad);
	m[15] = 1;
}
void InitZRotMat4x4(float *m, float angle_rad)
{
	for (int i = 0; i < 16; i++)
	{
		m[i] = 0;
	}
	m[0] =  cosf(angle_rad);
	m[1] = -sinf(angle_rad);
	m[4] =  sinf(angle_rad);
	m[5] =  cosf(angle_rad);
	m[10] = 1;
	m[15] = 1;
}
void InitTranslationMat4x4(float *m, float x, float y, float z)
{
	for (int i = 0; i < 16; i++)
	{
		m[i] = 0;
	}
	m[0] = 1;
	m[5] = 1;
	m[10] = 1;
	m[12] = x;
	m[13] = y;
	m[14] = z;
	m[15] = 1;
}
void Mat4x4QuickInverse(float *m, float *out)
{
	out[0] = m[0];
	out[1] = m[4];
	out[2] = m[8];
	out[3] = 0.0f;
	out[4] = m[1];
	out[5] = m[5];
	out[6] = m[9];
	out[7] = 0.0f;
	out[8] = m[2];
	out[9] = m[6];
	out[10] = m[10];
	out[11] = 0.0f;
	out[12] = -(m[12]*out[0] + m[13]*out[4] + m[14]*out[8]);
	out[13] = -(m[12]*out[1] + m[13]*out[5] + m[14]*out[9]);
	out[14] = -(m[12]*out[2] + m[13]*out[6] + m[14]*out[10]);
	out[15] = 1.0f;
}
void InitScaleMat4x4(float *m, float x, float y, float z)
{
	for (int i = 0; i < 16; i++)
	{
		m[i] = 0;
	}
	m[0] = x;
	m[5] = y;
	m[10] = z;
	m[15] = 1;
}
void InitProjectionMat4x4(float *m, float fov, int is_fov_vertical, int screen_width, int screen_height, float z_near, float z_far)
{
	double pi = 3.1415926535;
	float f = 1/tanf(fov*pi/180*0.5f);
	float q = z_far/(z_far-z_near);
	float aspect_ratio;
	
	for (int i = 0; i < 16; i++)
	{
		m[i] = 0;
	}
	
	if (is_fov_vertical != 0)
	{
		aspect_ratio = (float)screen_height/screen_width;
		m[0] = aspect_ratio*f;
		m[5] = f;
	} else {
		aspect_ratio = (float)screen_width/screen_height;
		m[0] = f;
		m[5] = aspect_ratio*f;
	}
	
	m[10] = q;
	m[11] = 1;
	m[14] = -q*z_near;
}
*/
