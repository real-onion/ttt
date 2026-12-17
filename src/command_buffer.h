/*
command_buffer.h - Command buffer stuff
2024-12-18, onion
*/

typedef struct environment_map environment_map;
struct environment_map
{
    u32 width_pow2;
    u32 height_pow2;
    SimpleImage *lod[4];
};

typedef enum CommandType CommandType;
enum CommandType
{
    COMMAND_TYPE_CLEAR,
    COMMAND_TYPE_SET_TRANSFORM,
    COMMAND_TYPE_SET_VERTICES,
    COMMAND_TYPE_RECTANGLE,
    COMMAND_TYPE_COORD_SYSTEM,
    COMMAND_TYPE_TRIANGLE
};

typedef struct
{
    u32 command_type;
} CommandHeader;

typedef struct
{
    v4 color;
} Command_Clear;

typedef struct Command_Set_Transform Command_SetTransform;
struct Command_Set_Transform
{
    mat4 transform;
};

typedef struct Command_Rectangle Command_Rectangle;
struct Command_Rectangle
{
    v4 color;
    v2 origin;
    v2 x_axis;
    v2 y_axis;
    SimpleImage *texture; 
};
typedef struct Command_Coord_System Command_Coord_System;
struct Command_Coord_System
{
    v4 color;
    v2 origin;
    v2 x_axis;
    v2 y_axis;
    SimpleImage *texture;
    SimpleImage *normal_map;
    
    environment_map *top;
    environment_map *middle;
    environment_map *bottom;
};

typedef struct
{
    v4 color;
    v3 points[3];
    v3 tex_points[3];
    SimpleImage *tex;
} Command_Triangle;

typedef struct
{
    SimpleImage *img;
    i32 index;
} Command_InitTexture;

typedef struct
{
    uptr *vertices;
    i32 *strides;
} Command_SetVertices;

void ClearCommandBuffer(CommandBuffer *cmdBuff)
{
    cmdBuff->used = 0;
    cmdBuff->cmd_count = 0;
}

// returns a pointer to a command struct
// TODO: compress this with some macro trick?
u8* PushCommand(CommandBuffer *cmdBuff, u32 command_type)
{
    CommandHeader *header = (CommandHeader*)(cmdBuff->base_memory + cmdBuff->used);
    header->command_type = command_type;
    cmdBuff->used += sizeof(*header);
    
    u8 *cmd = cmdBuff->base_memory + cmdBuff->used;
    
    switch (command_type)
    {
        case COMMAND_TYPE_CLEAR:
        {
        	cmdBuff->used += sizeof(Command_Clear);
        } break;

        case COMMAND_TYPE_SET_TRANSFORM:
        {
        	cmdBuff->used += sizeof(Command_SetTransform);
        } break;
        
        case COMMAND_TYPE_SET_VERTICES:
        {
        	cmdBuff->used += sizeof(Command_SetVertices);
        } break;
        
        case COMMAND_TYPE_RECTANGLE:
        {
        	cmdBuff->used += sizeof(Command_Rectangle);
        } break;
        
        case COMMAND_TYPE_COORD_SYSTEM:
        {
        	cmdBuff->used += sizeof(Command_Coord_System);
        } break;
        
        case COMMAND_TYPE_TRIANGLE:
        {
        	cmdBuff->used += sizeof(Command_Triangle);
        } break;
        /*
        case COMMAND_TYPE_INIT_TEXTURE:
        {
        	cmdBuff->used += sizeof(Command_InitTexture);
        } break;*/
        
        default: ASSERT(0); break;
    }
    
    ASSERT(cmdBuff->used <= cmdBuff->max_size);
    cmdBuff->cmd_count++;
    return cmd;
}

static void ClearCommand(CommandBuffer *cmdBuff, v4 color)
{
    Command_Clear *cmd = (Command_Clear*)PushCommand(cmdBuff, COMMAND_TYPE_CLEAR);
    cmd->color = color;
}

static void SetOrthographicCamera(CommandBuffer *cmdBuff, v2 visible_min, v2 visible_max)
{
    Command_SetTransform *cmd = (Command_SetTransform*)PushCommand(cmdBuff, COMMAND_TYPE_SET_TRANSFORM);
    v2 len = SubV2(visible_max, visible_min);
    v2 min = V2(visible_min.x/len.x, visible_min.y/len.y);
    mat4 transform =
    {
        1/len.x, 0,       0, 0,
        0,       1/len.y, 0, 0,
        0,       0,       1, 0,
        -min.x,  -min.y,  0, 1,
    };
    
    cmd->transform = transform;
}

static void SetVerticesCommand(CommandBuffer *cmdBuff, uptr *verts, i32 *strides)
{
    Command_SetVertices *cmd = (Command_SetVertices*)PushCommand(cmdBuff, COMMAND_TYPE_SET_VERTICES);
    cmd->vertices = verts;
    cmd->strides = strides;
}

static void RectangleCommand(CommandBuffer *cmdBuff, v4 color, rect2 bounds, SimpleImage *texture)
{
    Command_Rectangle *cmd = (Command_Rectangle*)PushCommand(cmdBuff, COMMAND_TYPE_RECTANGLE);
    v2 min = bounds.min;
    v2 max = bounds.max;
    cmd->color = color;
    cmd->origin = min;
    cmd->x_axis = V2(max.x-min.x, 0);
    cmd->y_axis = V2(0, max.y-min.y);
    cmd->texture = texture;
}

// TODO: remove
static void CoordSystemCommand(CommandBuffer *cmdBuff, v4 color, v2 origin, v2 x_axis, v2 y_axis, SimpleImage *texture, SimpleImage *normal_map,
						environment_map *top, environment_map *middle, environment_map *bottom)
{
    Command_Coord_System *cmd = (Command_Coord_System*)PushCommand(cmdBuff, COMMAND_TYPE_COORD_SYSTEM);
    cmd->color = color;
    cmd->origin = origin;
    cmd->x_axis = x_axis;
    cmd->y_axis = y_axis;
    cmd->texture = texture;
    cmd->normal_map = normal_map;
    cmd->top = top;
    cmd->middle = middle;
    cmd->bottom = bottom;
}

// TODO: Vec3* tex_pts or Vec2* tex_pts?
static void TriangleCommand(CommandBuffer *cmdBuff, v4 color, v3 *pts, v3i tri, v3* tex_pts, v3i tex_tri, SimpleImage *img)
{
    Command_Triangle *cmd = (Command_Triangle*)PushCommand(cmdBuff, COMMAND_TYPE_TRIANGLE);
    cmd->color = color;
    cmd->points[0] = pts[tri.p1];
    cmd->points[1] = pts[tri.p2];
    cmd->points[2] = pts[tri.p3];
    cmd->tex_points[0] = tex_pts[tex_tri.p1];
    cmd->tex_points[1] = tex_pts[tex_tri.p2];
    cmd->tex_points[2] = tex_pts[tex_tri.p3];
    cmd->tex = img;
}
