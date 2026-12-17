/*
simple_parser.h
2024-07-07, onion
*/

static char *FindNextToken(u32 str_size, char *str, u32 *leftover_size)
{
	for (u32 i = 0; i < str_size; i++)
	{
		if (str[i] == ' ' || str[i] == '\n' || str[i] == '\t')
		{
			continue;
		}
		*leftover_size = str_size - i;
		return &str[i];
	}
	*leftover_size = 0;
	return 0;
}
static char *FindNextLine(u32 str_size, char *str, u32 *leftover_size)
{
	for (u32 i = 0; i < str_size; i++)
	{
		if (str[i] == '\n' && i < str_size-1)
		{
			*leftover_size = str_size - i - 1;
			return &str[i]+1;
		}
	}
	*leftover_size = 0;
	return 0;
}
static char *ParseUInteger(u32 str_size, char *str, u32 *leftover_size, u32 *out)
{
	u32 result = 0;
	u32 i = 0;
	for (; i < str_size; i++)
	{
		if (str[i] < '0' || str[i] > '9')
		{
			break;
		}
		
		result = result*10 + str[i] - '0';
	}
	*out = result;
	*leftover_size = str_size - i;
	return &str[i];
}
static char *ParseInteger(u32 str_size, char *str, u32 *leftover_size, i32 *out)
{
	i32 result = 0;
	u32 i = 0;
	b32 is_negative = false;
	if (str[i] == '-')
	{
		is_negative = true;
		i++;
	}
	for (; i < str_size; i++)
	{
		if (str[i] < '0' || str[i] > '9')
		{
			break;
		}
		
		result = result*10 + str[i] - '0';
	}
	if (is_negative) result = -result;
	*out = result;
	*leftover_size = str_size - i;
	return &str[i];
}
static int CountNTString(char* str)
{
	int count = 0;
	while (*str && count < 128)
	{
		str++;
		count++;
	}
	return count;
}

static char *ParserAdvance(u32 str_size, char *str, u32 *leftover_size, u32 forward)
{
	u32 i = 0;
	for (; i < str_size; i++)
	{
		if (forward == 0)
		{
			break;
		}
		forward--;
	}
	*leftover_size = str_size - i;
	return &str[i];
}
static char *ParseFloat(u32 str_size, char *str, u32 *leftover_size, float *out)
{
	float result = 0.0f;
	//double result = 0.0f;
	u32 i = 0;
	u32 exponent = 0;
	u32 is_expo_neg = 0;
	u32 digits_before_point = 0;
	int before_point = 1;
	u32 last_i = 0;
	int special_notation = 0;
	int is_negative = 0;
	if (str[0] == '-')
	{
		digits_before_point++;
		is_negative = 1;
		//str++;
		i++;
	}
	for (; i < str_size; i++)
	{
		if ((str[i] == 'e' || str[i] == 'E') && (!special_notation))
		{
			// TODO: add a check for '+' ?
			special_notation = 1;
			last_i = i;
			if (i < str_size - 1 && str[i+1] == '-')
			{
				i++;
				is_expo_neg = 1;
			}
			
			continue;
		}
		if (special_notation)
		{
			if (str[i] < '0' || str[i] > '9')
			{
				break;
			}
			exponent = exponent*10 + str[i] - '0';
		}
		else
		{
			if (str[i] == '.' && before_point)
			{
				before_point = 0;
				continue;
			}
			if (str[i] < '0' || str[i] > '9')
			{
				last_i = i;
				break;
			}
			if (before_point)
			{
				digits_before_point++;
			}
			result = result*10.0f + str[i] - '0';
		}
	}
	if (digits_before_point != last_i)
	{
		float f = 1;
		for (; digits_before_point < last_i-1; digits_before_point++)
		{
			f *= 10;
		}
		float e = 1.0f;
		for (u32 a = 0; a < exponent; a++)
		{
			e *= 10;
		}
		if (is_expo_neg)
		{
			result /= e;
		} else {
			result *= e;
		}
		result /= f;
	}
	if (is_negative)
	{
		result = -result;
	}
	*out = (float)result;
	*leftover_size = str_size - i;
	return &str[i];
}
// TODO: add normal handling

static int LoadFileOBJ(SharedState *s, char *filename, v3 *points, i32 *points_count, v3i *triangles, i32 *triangles_count,
				v2 *tex_points, i32 *tex_points_count, v3i *texture_map, int *texture_map_count,
				v3 *normals, i32 *normals_count, v3i *normal_indices, i32 *normal_indices_count)
{
	int points_next_free      = points_count         ? *points_count         : 0;
	int triangles_next_free   = triangles_count      ? *triangles_count      : 0;
	int tex_points_next_free  = tex_points_count     ? *tex_points_count     : 0;
	int texture_map_next_free = texture_map_count    ? *texture_map_count    : 0;
	int _normals_count        = normals_count        ? *normals_count        : 0;
	int _normal_indices_count = normal_indices_count ? *normal_indices_count : 0;
	
	v3 null_point = {};
	v2 null_tex_point = {};
	if (points) points[points_next_free++] = null_point;
	if (tex_points) tex_points[tex_points_next_free++] = null_tex_point;
	if (normals) normals[_normals_count++] = null_point;
	
	void *memory = 0;
	//ASSERT(s->platform_read_whole_file);
	// u32 memory_size = s->platform_read_whole_file(s, filename, memory);
	u32 memory_size = 1;
	u32 leftover_size = memory_size;
	
	if (memory_size == 0)
	{
		ASSERT(!"failed to open obj file");
		return 0;
	}
	
	char *line = (char*)memory;

	while (leftover_size > 0)
	{
		if (line[0] == 'v' && line[1] == ' ' && points)
		{
			// Vertex
			line = ParserAdvance(leftover_size, line, &leftover_size, 2);
			Vec3 vals;

			line = ParseFloat(leftover_size, line, &leftover_size, &vals.x);
			line = FindNextToken(leftover_size, line, &leftover_size);
			line = ParseFloat(leftover_size, line, &leftover_size, &vals.y);
			line = FindNextToken(leftover_size, line, &leftover_size);
			line = ParseFloat(leftover_size, line, &leftover_size, &vals.z);

			points[points_next_free++] = vals;
			//points[points_next_free++] = {test, test2, test3};
		}
		else if (line[0] == 'v' && line[1] == 't' && line[2] == ' ' && tex_points)
		{
			// Texture vertex
			line = ParserAdvance(leftover_size, line, &leftover_size, 3);
			Vec2 vals;
			//float test = (float)atof(line);
			line = ParseFloat(leftover_size, line, &leftover_size, &vals.u);
			line = FindNextToken(leftover_size, line, &leftover_size);
			//float test2 = (float)atof(line);
			line = ParseFloat(leftover_size, line, &leftover_size, &vals.v);
			//ASSERT(ABS( test - vals.u) < 0.000001f);
			//ASSERT(ABS(test2 - vals.v) < 0.000001f);
			
			tex_points[tex_points_next_free++] = vals;
			//tex_points[tex_points_next_free++] = {test, test2};
		}
		else if (line[0] == 'v' && line[1] == 'n' && line[2] == ' ' && normals)
		{
			// Normal
			line = ParserAdvance(leftover_size, line, &leftover_size, 3);
			Vec3 vals;

			line = ParseFloat(leftover_size, line, &leftover_size, &vals.x);
			line = FindNextToken(leftover_size, line, &leftover_size);
			line = ParseFloat(leftover_size, line, &leftover_size, &vals.y);
			line = FindNextToken(leftover_size, line, &leftover_size);
			line = ParseFloat(leftover_size, line, &leftover_size, &vals.z);

			normals[_normals_count++] = vals;
		} else if (line[0] == 'f' && line[1] == ' ') {
			// Face
			line = ParserAdvance(leftover_size, line, &leftover_size, 2);
			v3i tri = {};
			v3i tri_tex = {};
			v3i tri_normal = {};
			
			for (int i = 0; i < 3; i++)
			{
				line = FindNextToken(leftover_size, line, &leftover_size);
				line = ParseInteger(leftover_size, line, &leftover_size, &tri.elem[i]);
				//tri.elem[i]--;
				if (line[0] == '/')
				{
					line = ParserAdvance(leftover_size, line, &leftover_size, 1);
					line = ParseInteger(leftover_size, line, &leftover_size, &tri_tex.elem[i]);
					//tri_tex.elem[i]--;
					if (line[0] == '/')
					{
						// Normal indices
						line = ParserAdvance(leftover_size, line, &leftover_size, 1);
						line = ParseInteger(leftover_size, line, &leftover_size, &tri_normal.elem[i]);
					}
				}
			}
			
			if (triangles)
			{
				triangles[triangles_next_free++] = tri;
			}
			if (texture_map)
			{
				texture_map[texture_map_next_free++] = tri_tex;
			}
			if (normal_indices)
			{
				normal_indices[_normal_indices_count++] = tri_normal;
			}
		}
		
		line = FindNextLine(leftover_size, line, &leftover_size);
	}
	
	for (i32 i = 0; i < triangles_next_free; i++)
	{
		for (i32 j = 0; j < 3; j++)
		{
			if (triangles && triangles[i].elem[j] < 0) triangles[i].elem[j] = points_next_free + triangles[i].elem[j];
			if (texture_map && texture_map[i].elem[j] < 0) texture_map[i].elem[j] = tex_points_next_free + texture_map[i].elem[j];
			if (normal_indices && normal_indices[i].elem[j] < 0) normal_indices[i].elem[j] = _normal_indices_count + normal_indices[i].elem[j];
		}
	}
	
	//ASSERT(line < (char*)memory+memory_size);
	//ASSERT(s->platform_free_file_memory);
	// s->platform_free_file_memory(s, memory); // TODO: uncomment this
	if (points_count) *points_count = points_next_free;
	if (triangles_count) *triangles_count = triangles_next_free;
	if (tex_points_count) *tex_points_count = tex_points_next_free;
	if (texture_map_count) *texture_map_count = texture_map_next_free;
	if (normals_count) *normals_count = _normals_count;
	if (normal_indices_count) *normal_indices_count = _normal_indices_count;
	
	return 1;
}
/*
static int LoadFileOBJ(char *filename, Vec3 *points, int *points_count, Vec3i *triangles, int *triangles_count,
				Vec2 *tex_points, int *tex_points_count, Vec3i *texture_map, int *texture_map_count,
				Vec3 *normals, int *normals_count, Vec3i *normal_indices, int *normal_indices_count)
{
	int points_next_free      = points_count         ? *points_count         : 0;
	int triangles_next_free   = triangles_count      ? *triangles_count      : 0;
	int tex_points_next_free  = tex_points_count     ? *tex_points_count     : 0;
	int texture_map_next_free = texture_map_count    ? *texture_map_count    : 0;
	int _normals_count        = normals_count        ? *normals_count        : 0;
	int _normal_indices_count = normal_indices_count ? *normal_indices_count : 0;
	
	Vec3 null_point = {};
	Vec2 null_tex_point = {};
	if (points) points[points_next_free++] = null_point;
	if (tex_points) tex_points[tex_points_next_free++] = null_tex_point;
	if (normals) normals[_normals_count++] = null_point;
	
	void *memory;
	u32 memory_size = W32PlatformReadWholeFile(filename, memory);
	u32 leftover_size = memory_size;
	
	if (memory_size == 0)
	{
		ASSERT(!"failed to open obj file");
		return 0;
	}
	
	char *line = (char*)memory;

	while (leftover_size > 0)
	{
		if (line[0] == 'v' && line[1] == ' ' && points)
		{
			// Vertex
			line = ParserAdvance(leftover_size, line, &leftover_size, 2);
			Vec3 vals;
			line = FindNextToken(leftover_size, line, &leftover_size);//
			line = ParseFloat(leftover_size, line, &leftover_size, &vals.x);
			line = FindNextToken(leftover_size, line, &leftover_size);
			line = ParseFloat(leftover_size, line, &leftover_size, &vals.y);
			line = FindNextToken(leftover_size, line, &leftover_size);
			line = ParseFloat(leftover_size, line, &leftover_size, &vals.z);

			points[points_next_free++] = vals;
			//points[points_next_free++] = {test, test2, test3};
		}
		else if (line[0] == 'v' && line[1] == 't' && line[2] == ' ' && tex_points)
		{
			// Texture vertex
			line = ParserAdvance(leftover_size, line, &leftover_size, 3);
			Vec2 vals;
			line = FindNextToken(leftover_size, line, &leftover_size);//
			//float test = (float)atof(line);
			line = ParseFloat(leftover_size, line, &leftover_size, &vals.u);
			line = FindNextToken(leftover_size, line, &leftover_size);
			//float test2 = (float)atof(line);
			line = ParseFloat(leftover_size, line, &leftover_size, &vals.v);
			//ASSERT(ABS( test - vals.u) < 0.000001f);
			//ASSERT(ABS(test2 - vals.v) < 0.000001f);
			
			tex_points[tex_points_next_free++] = vals;
			//tex_points[tex_points_next_free++] = {test, test2};
		}
		else if (line[0] == 'v' && line[1] == 'n' && line[2] == ' ' && normals)
		{
			// Normal
			line = ParserAdvance(leftover_size, line, &leftover_size, 3);
			Vec3 vals;
			line = FindNextToken(leftover_size, line, &leftover_size);//
			line = ParseFloat(leftover_size, line, &leftover_size, &vals.x);
			line = FindNextToken(leftover_size, line, &leftover_size);
			line = ParseFloat(leftover_size, line, &leftover_size, &vals.y);
			line = FindNextToken(leftover_size, line, &leftover_size);
			line = ParseFloat(leftover_size, line, &leftover_size, &vals.z);

			normals[_normals_count++] = vals;
		} else if (line[0] == 'f' && line[1] == ' ') {
			// Face
			line = ParserAdvance(leftover_size, line, &leftover_size, 2);
			line = FindNextToken(leftover_size, line, &leftover_size);//
			Vec3i tri;
			Vec3i tri_tex;
			Vec3i tri_normal;
			
			for (int i = 0; i < 3; i++)
			{
				line = FindNextToken(leftover_size, line, &leftover_size);
				line = ParseInteger(leftover_size, line, &leftover_size, &tri.elem[i]);
				//tri.elem[i]--;
				if (line[0] == '/')
				{
					line = ParserAdvance(leftover_size, line, &leftover_size, 1);
					line = ParseInteger(leftover_size, line, &leftover_size, &tri_tex.elem[i]);
					//tri_tex.elem[i]--;
					if (line[0] == '/')
					{
						// Normal indices
						line = ParserAdvance(leftover_size, line, &leftover_size, 1);
						line = ParseInteger(leftover_size, line, &leftover_size, &tri_normal.elem[i]);
					}
				}
			}
			
			if (triangles)
			{
				triangles[triangles_next_free++] = tri;
			}
			if (texture_map)
			{
				texture_map[texture_map_next_free++] = tri_tex;
			}
			if (normal_indices)
			{
				normal_indices[_normal_indices_count++] = tri_normal;
			}
			
			//line = FindNextToken(leftover_size, line, &leftover_size);//
			while (line[0] == ' ')
			line = ParserAdvance(leftover_size, line, &leftover_size, 1);
			if (line[0] != '\n' && line[0] != '\0')
			{
				tri.elem[1] = tri.elem[2];
				//line = FindNextToken(leftover_size, line, &leftover_size);
				line = ParseInteger(leftover_size, line, &leftover_size, &tri.elem[2]);
				//tri.elem[i]--;
				if (line[0] == '/')
				{
					line = ParserAdvance(leftover_size, line, &leftover_size, 1);
					line = ParseInteger(leftover_size, line, &leftover_size, &tri_tex.elem[2]);
					//tri_tex.elem[i]--;
					if (line[0] == '/')
					{
						// Normal indices
						line = ParserAdvance(leftover_size, line, &leftover_size, 1);
						line = ParseInteger(leftover_size, line, &leftover_size, &tri_normal.elem[2]);
					}
				}
				if (tri.elem[2] != 0)
				{
					if (triangles)
					{
						triangles[triangles_next_free++] = tri;
					}
					if (texture_map)
					{
						texture_map[texture_map_next_free++] = tri_tex;
					}
					if (normal_indices)
					{
						normal_indices[_normal_indices_count++] = tri_normal;
					}
				}
			}
		}
		
		line = FindNextLine(leftover_size, line, &leftover_size);
	}
	
	for (i32 i = 0; i < triangles_next_free; i++)
	{
		for (i32 j = 0; j < 3; j++)
		{
			if (triangles && triangles[i].elem[j] < 0) triangles[i].elem[j] = points_next_free + triangles[i].elem[j];
			if (texture_map && texture_map[i].elem[j] < 0) texture_map[i].elem[j] = tex_points_next_free + texture_map[i].elem[j];
			if (normal_indices && normal_indices[i].elem[j] < 0) normal_indices[i].elem[j] = _normal_indices_count + normal_indices[i].elem[j];
		}
	}
	
	//ASSERT(line < (char*)memory+memory_size);
	W32PlatformFreeFileMemory(memory);
	if (points_count) *points_count = points_next_free;
	if (triangles_count) *triangles_count = triangles_next_free;
	if (tex_points_count) *tex_points_count = tex_points_next_free;
	if (texture_map_count) *texture_map_count = texture_map_next_free;
	if (normals_count) *normals_count = _normals_count;
	if (normal_indices_count) *normal_indices_count = _normal_indices_count;
	
	return 1;
}*/
