/*
project_cube3d.h - a simple 3d model renderer
This project features:
- 3d world transformations
- view transformation
- 3d to 2d projection
- back face culling
- texturing
- triangle edge clipping
Project is single threaded and struggles to render high amount of triangles (~10 FPS while rendering ~50k triangles)
2023-12-24, onion
*/
#define VEC3_STACK_COUNT 100


typedef struct FreeListNode FreeListNode;
struct FreeListNode
{
    v3i data;
    FreeListNode *next;
    FreeListNode *prev;
};

typedef struct FreeList FreeList;
struct FreeList
{
    FreeListNode *first;
    FreeListNode *last;
    FreeListNode *first_free;
    i32 size;
};

static void InitFreeList(FreeList *list)
{
    list->first = 0;
    list->last = 0;
    list->first_free = 0;
    list->size = 0;
}
// TODO: add checks in case memory didn't get allocated?
static void FreeListPushFront(MemoryArena *arena, FreeList *list, v3i data)
{
    FreeListNode *node;
    if (list->first_free)
    {
        node = list->first_free;
        list->first_free = node->next;
    } else {
        node = ArenaPushType(arena, FreeListNode);
    }
    node->data = data;
    node->prev = 0;
    node->next = list->first;
    list->size++;
    
    if (list->first == 0)
    {
        list->first = list->last = node;
        return;
    }
    
    FreeListNode *first_node = list->first;
    first_node->prev = node;
    
    list->first = node;
}
static void FreeListPushBack(MemoryArena *arena, FreeList *list, v3i data)
{
	FreeListNode *node;
	if (list->first_free)
	{
		node = list->first_free;
		list->first_free = node->next;
	} else {
		node = ArenaPushType(arena, FreeListNode);
		//ZeroMemory((u8*)node, 32);
	}
	node->data = data;
	node->prev = list->last;
	node->next = 0;
	list->size++;
	
	if (list->first == 0)
	{
		list->first = list->last = node;
		return;
	}
	
	FreeListNode *last_node = list->last;
	last_node->next = node;
	
	list->last = node;
}
static void FreeListPopFront(FreeList *list)
{
	if (list->first == 0)
	{
		return;
	}
	
	FreeListNode *node = list->first;
	
	FreeListNode *first_node = node->next;
	
	list->first = first_node;
	
	if (first_node != 0)
	{
		first_node->prev = 0;
	}
    else
    {
		list->last = 0;
	}
	
	node->next = list->first_free;
	list->first_free = node;
	list->size--;
}
static void FreeListPopBack(FreeList *list)
{
	if (list->first == 0)
	{
		return;
	}
	
	FreeListNode *node = list->last;
	
	FreeListNode *last_node = node->prev;
	
	list->last = last_node;
	
	if (last_node != 0)
	{
		last_node->next = 0;
	}
    else
    {
		list->first = 0;
	}

	node->next = list->first_free;
	list->first_free = node;
	list->size--;
}
static void FreeListClear(FreeList *list)
{
	if (list->first)
	{
		list->last->next = list->first_free;
		list->first_free = list->first;
		list->first = 0;
		list->last = 0;
		list->size = 0;
	}
}
static void CheckFreeList(FreeList *list)
{
	int len = 0;
	FreeListNode *n = list->first;
	while (n)
	{
		n = n->next;
		len++;
	}
	ASSERT(len == list->size);
}

typedef struct
{
	v3 offset;
	
	i32 last_mouse_x;
	i32 last_mouse_y;
	i32 was_lmb_down;
	
	f32 pitch;
	f32 yaw;
	f32 roll;
	
	f32 cube_yaw;
	f32 cube_pitch;
	
	SimpleImage image;
	
	v3i* tris;
	i32 tris_count;
	v3i* tris_tex_map;
	i32 tris_tex_map_count;
	
	v3 *verts;
	i32 verts_count;
	v2 *tex_verts;
	i32 tex_verts_count;
	
	MemoryArena arena;
} ProjectState3DCube;

static UPDATE_PROJECT_FUNCTION(UpdateProject3DCube)
{
    if (!state->project_memory_is_init)
    {
        ProjectState3DCube *p_state = (ProjectState3DCube *)state->project_memory;
        p_state->offset = V3(0, 0, -5);

        p_state->arena.base = (u8*)(state->project_memory) + sizeof(ProjectState3DCube);
        p_state->arena.size = state->project_memory_size - sizeof(ProjectState3DCube);

        p_state->verts = ArenaPushArray(&p_state->arena, VEC3_STACK_COUNT, v3);
        p_state->tex_verts = ArenaPushArray(&p_state->arena, VEC3_STACK_COUNT, Vec2);

        p_state->tris = ArenaPushArray(&p_state->arena, VEC3_STACK_COUNT, v3i);
        p_state->tris_tex_map = ArenaPushArray(&p_state->arena, VEC3_STACK_COUNT, v3i);

        char model_path[128];
        //char texture_path[128];
        // char *asset_path = "../assets/";
        // ConcatNT(asset_path, (char*)"cube.obj", model_path);
        //ConcatNT(asset_path, (char*)"test.bmp", texture_path);
        // ConcatNT(asset_path, (char*)"checkerboard.ppm", texture_path);
        LoadFileOBJ(state, model_path, p_state->verts, &p_state->verts_count, p_state->tris, &p_state->tris_count,
                    p_state->tex_verts, &p_state->tex_verts_count, p_state->tris_tex_map, &p_state->tris_tex_map_count, 0, 0, 0, 0);
        /*oldLoadFileOBJ(state, model_path, p_state->verts, &p_state->verts_count, p_state->tris, &p_state->tris_count,
                    p_state->tex_verts, &p_state->tex_verts_count, p_state->tris_tex_map, &p_state->tris_tex_map_count);*/

        // TODO: IMPLEMENT THIS!
        //p_state->image = ParseImage(p_state->arena, texture_path, &p_state->image);
        state->project_memory_is_init = true;
    }
        
    
	ProjectState3DCube *game_state = (ProjectState3DCube*)(state->project_memory);
	f32 delta_time = state->delta_time;
	
	// TODO: add memory arena function to track memory used
	size_t memory_used = game_state->arena.used;
	
	uptr verts[] = { (uptr)&game_state->verts, (uptr)&game_state->tex_verts };
	i32 strides[] = { sizeof(f32)*3, sizeof(f32)*2 };
	ClearCommand(&state->cmdBuff, V4(.45f, .45f, 0.9f, 1.0f));
	SetVerticesCommand(&state->cmdBuff, verts, strides);
	v3 cmd_color = { 1.0f, 1.0f, 1.0f };
	for (int i = 0; i < game_state->tris_count; i++)
	{
		//TriangleCommand(&state->cmdBuff, game_state->tris, game_state->tris_tex_map, &game_state->image);
    }
    
    f32 *depth_buffer;
    i32 client_width = state->bitBuff.width;
    i32 client_height = state->bitBuff.height;
    depth_buffer = ArenaPushArray(&game_state->arena, client_width*client_height, f32);
    
    i32 verts_transformed_next_free = 0;
    v3 *verts_transformed = ArenaPushArray(&game_state->arena, VEC3_STACK_COUNT, Vec3);
    i32 verts_viewed_next_free = 0;
    v3 *verts_viewed = ArenaPushArray(&game_state->arena, VEC3_STACK_COUNT, Vec3);
    i32 verts_projected_next_free = 0;
    v3 *verts_projected = ArenaPushArray(&game_state->arena, VEC3_STACK_COUNT, Vec3);
    
    v3i *tris_clipped = ArenaPushArray(&game_state->arena, VEC3_STACK_COUNT, v3i);
    i32 tris_clipped_next_free = 0;

    v3 *clipped_tex_verts = ArenaPushArray(&game_state->arena, VEC3_STACK_COUNT, Vec3);
    i32 clipped_tex_verts_count = 0;
    
    v3i *tex_map_clipped = ArenaPushArray(&game_state->arena, VEC3_STACK_COUNT, v3i);
    i32 tex_map_clipped_count = 0;
    
    v3 *tri_colors = ArenaPushArray(&game_state->arena, VEC3_STACK_COUNT, Vec3);
    i32 tri_colors_count = 0;
    
    // Mouse input -> camera rotation control
    
    if (/*state->input.is_lmb_down & */1)
	{
		if (/*(game_state->was_lmb_down & 1) ==*/ 0)
		{
			//game_state->was_lmb_down = 1;
			game_state->last_mouse_x = state->input.mouse_x;
			game_state->last_mouse_y = state->input.mouse_y;
		}
        else
        {
			// Camera rotation by mouse
			//game_state->yaw   += 0.005f*(-state->mouse_x+game_state->last_mouse_x);
			//game_state->pitch -= 0.005f*(-state->mouse_y+game_state->last_mouse_y);
			
			// Model rotation by mouse
			game_state->cube_pitch -= 0.005f*(-state->input.mouse_x+game_state->last_mouse_x);
			game_state->cube_yaw -= 0.005f*(-state->input.mouse_y+game_state->last_mouse_y);
			
			game_state->last_mouse_x = state->input.mouse_x;
			game_state->last_mouse_y = state->input.mouse_y;
		}
		//game_state->x_offset += 1.0f*delta_time;
	}
    else
    {
		game_state->was_lmb_down = 0;
	}
	
	if (KeyIsDown(&state->input, INPUT_LEFT))
	{
		game_state->cube_yaw -= delta_time*1;
	}
	if (KeyIsDown(&state->input, INPUT_RIGHT))
	{
		game_state->cube_yaw += delta_time*1;
	}
	if (KeyIsDown(&state->input, INPUT_DOWN))
	{
		game_state->cube_pitch += delta_time*1;
	}
	if (KeyIsDown(&state->input, INPUT_UP))
	{
		game_state->cube_pitch -= delta_time*1;
	}

	f32 z_near = 0.01f;
	//f32 z_far = 1000.0f;
	Mat4 proj_mat4 = MakeProjectionMat4(90.0f, 1, state->bitBuff.width, state->bitBuff.height, z_near, 1000.0f);
	
	v4 target = {0.0f, 0.0f, 1.0f};
	v3 target_final;

	// v4 target_rot_yx = target * MakeXRotMat4(-game_state->pitch) * MakeYRotMat4(game_state->yaw);
	v4 target_rot_yx = MulV4Mat4(MulV4Mat4(target, MakeXRotMat4(-game_state->pitch)), MakeYRotMat4(game_state->yaw));
	
	f32 move_scale = 1.0f;
	if (KeyIsDown(&state->input, 'W'))
	{
		game_state->offset = AddV3(game_state->offset, ScaleV3(ScaleV3(target_rot_yx.xyz, delta_time), move_scale));
	}
	if (KeyIsDown(&state->input, 'A'))
	{
		game_state->offset.z += target_rot_yx.x*delta_time*move_scale;
		//game_state->y_offset += target_rot_yx.y*delta_time*move_scale;
		game_state->offset.x -= target_rot_yx.z*delta_time*move_scale;
	}
	if (KeyIsDown(&state->input, 'S'))
	{
		game_state->offset = SubV3(game_state->offset, ScaleV3(target_rot_yx.xyz, delta_time*move_scale));
	}
	if (KeyIsDown(&state->input, 'D'))
	{
		game_state->offset.z -= target_rot_yx.x*delta_time*move_scale;
		//game_state->y_offset -= target_rot_yx.y*delta_time*move_scale;
		game_state->offset.x += target_rot_yx.z*delta_time*move_scale;
	}
	if (KeyIsDown(&state->input, ' '))
	{
		game_state->offset.y += delta_time*2*move_scale;
	}
	if (KeyIsDown(&state->input, INPUT_LSHIFT))
	{
		game_state->offset.y -= delta_time*2*move_scale;
	}
	
	v3 pos = game_state->offset;
	target_final = AddV3(pos, target_rot_yx.xyz);
	
	v3 up = V3(0, 1, 0 );
	Mat4 look_at_mat4 = QuickInverseMat4(MakePointAtMat4(pos, target_final, up));
	Mat4 combined_mat4 = MulMat4Mat4(MulMat4Mat4(MulMat4Mat4(MakeScaleMat4(V3(1, 1, 1)), MakeYRotMat4(game_state->cube_pitch)), MakeXRotMat4(game_state->cube_yaw)), MakeTranslationMat4(V3(0.0f, 0.0f, 4.0f)));
		
	int clr = 0xFFFFFFFF;
    // int clr = MakeColor(255,255,255,255);
	
	// Apply world transformations to vertices
	for (int i = 0; i < game_state->verts_count; i++)
	{
		f32 *vx = game_state->verts[i].elem;
		v4 vec = MulV4Mat4(V4(vx[0], vx[1], vx[2], 1), combined_mat4);
		verts_transformed[verts_transformed_next_free++] = vec.xyz;
	}
	
	// Apply view matrix
	for (int i = 0; i < verts_transformed_next_free; i++)
	{
		f32 *vx = verts_transformed[i].elem;
		v4 vec = V4(vx[0], vx[1], vx[2], 1);
		vec = MulV4Mat4(vec, look_at_mat4);
		
		verts_viewed[verts_viewed_next_free++] = vec.xyz;
	}
	
	for (i32 i = 0; i < game_state->tex_verts_count; i++)
	{
		f32 *vx = game_state->tex_verts[i].elem;
		clipped_tex_verts[clipped_tex_verts_count++] = V3(vx[0], vx[1], 1.0f);
	}
	
	//u64 time_begin_clip = __rdtsc();
	i32 count = -1;
	for (;count < game_state->tris_count-1;)
	{
		count++;
		i32 *tri = game_state->tris[count].elem;
        i32 line_color = 0xFF78FF78;
        // i32 line_color = MakeColor(255, 120, 255, 120);
		v3 vec1 = SubV3(verts_transformed[tri[1]], verts_transformed[tri[0]]);
		v3 vec2 = SubV3(verts_transformed[tri[2]], verts_transformed[tri[0]]);
		v3 norm = NozV3(CrossProdV3(vec1, vec2));

		if (DotProdV3(norm, SubV3(verts_transformed[tri[0]], pos)) <= 0)
		{
			// Simple directional lighting
			v3 light_dir = NozV3(V3(0.0f, 0.0f, -1.0f));
			f32 koef = ABS(DotProdV3(norm, light_dir));
			if (koef < 0.01f)
				koef = 0.01f;
			v3 tri_color = V3(koef, koef, koef);
			
			// Near z clipping
			i32 count_clipped_triangles = 0;
			v3i tri_clipped[2];
			v3i tex_clipped[2];
			v3 plane_normal = V3(0.0f, 0.0f, 1.0f);
			v3 plane_point = V3(0.0f, 0.0f, z_near*5);
			
			count_clipped_triangles = ClipAgainstPlane(plane_normal, plane_point, verts_viewed, &verts_viewed_next_free, clipped_tex_verts, &clipped_tex_verts_count,
					tri, game_state->tris_tex_map[count].elem, tri_clipped[0].elem, tex_clipped[0].elem, tri_clipped[1].elem, tex_clipped[1].elem);

			for (i32 i = 0; i < count_clipped_triangles; i++)
			{
				tris_clipped[tris_clipped_next_free++] = tri_clipped[i];
				tri_colors[tri_colors_count++] = tri_color;
				tex_map_clipped[tex_map_clipped_count++] = tex_clipped[i];
			}
		}
	}
	
	FreeList *tri_batch = ArenaPushType(&game_state->arena, FreeList);
	FreeList *tex_batch = ArenaPushType(&game_state->arena, FreeList);
	InitFreeList(tri_batch);
	InitFreeList(tex_batch);
	i32 color_count = 0;
	for (;color_count < tris_clipped_next_free;)
	{
		i32 *tri = tris_clipped[color_count].elem;
		i32 *tex_map = tex_map_clipped[color_count].elem;
		v3 tri_color = tri_colors[color_count++];
		v3i tri_clipped[2];
		v3i tex_clipped[2];
		v3 plane_normal0 = V3(0.0f, 1.0f, 0.0f); // bottom
		v3  plane_point0 = V3(0.0f, -100.0f, 0.0f);
		v3 plane_normal1 = V3(0.0f, -1.0f, 0.0f); // top
		v3  plane_point1 = V3(0.0f, 100.0f, 0.0f);
		v3 plane_normal2 = V3(1.0f, 0.0f, 0.0f); // left
		v3  plane_point2 = V3(-100.0f, 0.0f, 0.0f);
		v3 plane_normal3 = V3(-1.0f, 0.0f, 0.0f); // right
		v3  plane_point3 = V3(100.0f, 0.0f, 0.0f);
		
		FreeListClear(tri_batch);
		FreeListClear(tex_batch);

		FreeListPushBack(&game_state->arena, tri_batch, V3i(tri[0], tri[1], tri[2]));
		FreeListPushBack(&game_state->arena, tex_batch, V3i(tex_map[0], tex_map[1], tex_map[2]));
		
		i32 new_triangles = 1;
		
		for (i32 plane = 0; plane < 4; plane++)
		{
			i32 count_clipped_triangles = 0;
			while (new_triangles > 0)
			{
				v3i test = tri_batch->first->data;
				v3i t_test = tex_batch->first->data;
				
				FreeListPopFront(tri_batch);
				FreeListPopFront(tex_batch);

				new_triangles--;
				switch (plane)
				{
					case 0: count_clipped_triangles = 
						ClipAgainstPlane(plane_normal0, plane_point0, verts_projected, &verts_viewed_next_free, clipped_tex_verts, &clipped_tex_verts_count, test.elem, t_test.elem,
						tri_clipped[0].elem, tex_clipped[0].elem,                                                    
						tri_clipped[1].elem, tex_clipped[1].elem); break;                                            
					case 1: count_clipped_triangles =                                                      
						ClipAgainstPlane(plane_normal1, plane_point1, verts_viewed, &verts_viewed_next_free, clipped_tex_verts, &clipped_tex_verts_count, test.elem, t_test.elem,
						tri_clipped[0].elem, tex_clipped[0].elem,                                                    
						tri_clipped[1].elem, tex_clipped[1].elem); break;                                            
					case 2: count_clipped_triangles =                                                      
						ClipAgainstPlane(plane_normal2, plane_point2, verts_viewed, &verts_viewed_next_free, clipped_tex_verts, &clipped_tex_verts_count, test.elem, t_test.elem,
						tri_clipped[0].elem, tex_clipped[0].elem,                                                    
						tri_clipped[1].elem, tex_clipped[1].elem); break;                                            
					case 3: count_clipped_triangles =                                                      
						ClipAgainstPlane(plane_normal3, plane_point3, verts_viewed, &verts_viewed_next_free, clipped_tex_verts, &clipped_tex_verts_count, test.elem, t_test.elem,
						tri_clipped[0].elem, tex_clipped[0].elem,
						tri_clipped[1].elem, tex_clipped[1].elem); break;
				}

				for (i32 i = 0; i < count_clipped_triangles; i++)
				{
					FreeListPushBack(&game_state->arena, tri_batch, tri_clipped[i]);
					FreeListPushBack(&game_state->arena, tex_batch, tex_clipped[i]);
				}
			}
			new_triangles = tri_batch->size;
			ASSERT(tri_batch->size == tex_batch->size);
		}
		
		FreeListNode *node = tri_batch->first;
		FreeListNode *t_node = tex_batch->first;
		while (node)
		{
			i32 *tt = t_node->data.elem;
			i32 *t = node->data.elem;
			/*
			TextureTrianglef(state->bitBuff,
							   verts_projected[t[0]].x,   verts_projected[t[0]].y,
							clipped_tex_verts[tt[0]].x,clipped_tex_verts[tt[0]].y,clipped_tex_verts[tt[0]].z,
							   verts_projected[t[1]].x,   verts_projected[t[1]].y,
							clipped_tex_verts[tt[1]].x,clipped_tex_verts[tt[1]].y, clipped_tex_verts[tt[1]].z,
							   verts_projected[t[2]].x,   verts_projected[t[2]].y,
							clipped_tex_verts[tt[2]].x,clipped_tex_verts[tt[2]].y, clipped_tex_verts[tt[2]].z,
							&game_state->image, depth_buffer);*/
			v4 cmd_color_ = V4(tri_color.r, tri_color.g, tri_color.b, 1.0f);
			f32 *vx = verts_viewed[t[0]].elem;
			v4 vec[3] = {verts_viewed[t[0]].x, verts_viewed[t[0]].y, verts_viewed[t[0]].z, 1,
							verts_viewed[t[1]].x, verts_viewed[t[1]].y, verts_viewed[t[1]].z, 1,
							verts_viewed[t[2]].x, verts_viewed[t[2]].y, verts_viewed[t[2]].z, 1};
			vec[0] = MulV4Mat4(vec[0], proj_mat4);
			vec[1] = MulV4Mat4(vec[1], proj_mat4);
			vec[2] = MulV4Mat4(vec[2], proj_mat4);
			v3 vecs[3] = {vec[0].x / vec[0].w + 0.5f, vec[0].y / vec[0].w + 0.5f, vec[0].z,
							vec[1].x / vec[1].w + 0.5f, vec[1].y / vec[1].w + 0.5f, vec[1].z,
							vec[2].x / vec[2].w + 0.5f, vec[2].y / vec[2].w + 0.5f, vec[2].z};
			//verts_projected[verts_projected_next_free++] = { vec.x/vec.w+0.5f, vec.y/vec.w+0.5f, vec.z };
			v3i finaltri = {0,1,2};
			TriangleCommand(&state->cmdBuff, cmd_color_, vecs, finaltri, clipped_tex_verts, t_node->data, &game_state->image);

			node = node->next;
			t_node = t_node->next;
		}
		
	}
	
	// Project 3D vertices onto 2D screen
	/*int yac = 0;
	while (yac < verts_viewed_next_free)
	{
		float *vx = verts_viewed[yac].elem;
		Vec4 vec = {vx[0], vx[1], vx[2], 1};
		vec = vec * proj_mat4;
		
		//clipped_tex_verts[yac].x /= vec.w;
		//clipped_tex_verts[yac].y /= vec.w;
		//clipped_tex_verts[yac].z = 1.0f / vec.w;
		verts_projected[verts_projected_next_free++] = { vec.x/vec.w+0.5f, vec.y/vec.w+0.5f, vec.z };
		yac++;
	}*/
	
	
	game_state->arena.used = memory_used;
	
	// Sound
	for (i32 i = 0; i < state->soundBuff.samples_to_fill; i++)
	{
		i16 value = 0;
		((i16*)(state->soundBuff.buffer))[2*i] = value;
		((i16*)(state->soundBuff.buffer))[2*i+1] = value;
	}
}
