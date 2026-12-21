extern void print_cstring(char *str);
extern int js_load_asset_file(unsigned int str_len, unsigned char *str, unsigned int max_capacity, unsigned char *memory);
extern double get_timestamp_ms();

#include "../src/ttt.c"

#include "../src/platform_simple_renderer.h"


static void print_fmt(const char *fmt, ...)
{
    char temp[4096];
    va_list args;

    va_start(args, fmt);

    vsnprintf((char *)temp, sizeof(temp), fmt, args);

    va_end(args);
    print_cstring(temp);
}


// NOTE: Allocates memory in zero-initialized pages. Returns number of allocated bytes
static void* WasmAlloc(size_t size_in_bytes)
{
    void *result = 0;
    size_t number_of_pages = (size_in_bytes + 0xFFFF) >> 16;
    size_t old_number_of_pages = __builtin_wasm_memory_grow(0, number_of_pages);
    if (old_number_of_pages == SIZE_T_MAX)
    {
        return result;
    }
    result = (void *)(old_number_of_pages << 16);
    return result;
}

// NOTE: globals are initialized to zero
static i32 global_initialized;
static i32 *global_pixels;
static SharedState global_state;
static MemoryArena global_arena;
static MemoryArena *global_profiler_arena;

u8* get_input_buffer_ptr()
{
    return global_state.input.keys;
}

static i32 ConvertColor(i32 color)
{
    // AARRGGBB -> AABBGGRR
    i32 r = color & 0x00FF0000;
    i32 g = color & 0x0000FF00;
    i32 b = color & 0x000000FF;
    i32 a = color & 0xFF000000;

    r >>= 16;
    b <<= 16;
    
    i32 result = r | g | b | a;
    return result;
}

static PLATFORM_READ_ENTIRE_ASSET_FILE(WasmReadEntireAssetFile)
{
    string result = {};
    string dir = STRING("/assets/");
    string full_path = Concat(arena, dir, filename);
    u32 max_capacity = arena->size - arena->used;
    u8 *memory = arena->base+arena->used;

    i32 bytes_written = js_load_asset_file(full_path.count, full_path.data, max_capacity, memory);

    if (bytes_written)
    {
        arena->used += bytes_written;
        result.count = bytes_written;
        result.data = memory;
    }
    
    return result;
}


i32* update_and_render(i32 width, i32 height, f64 delta_time, f64 mouse_x, f64 mouse_y)
{
    SharedState *state = &global_state;
    MemoryArena *arena = &global_arena;
    
    if (!global_initialized)
    {
        u32 arena_size = MEGABYTES(20);
        arena->size = arena_size;
        arena->base = WasmAlloc(arena_size);
        
        // i32 pixel_count = width * height;
        // pixels = (i32*)WasmAlloc(sizeof(i32) * pixel_count);

        i32 max_width = 1920;
        i32 max_height = 1080;

        state->bitBuff.bits = ArenaPushArrayNoZero(arena, max_height*max_height, i32);

        u32 project_memory_size = MEGABYTES(10);
        state->project_memory_size = project_memory_size;
        state->project_memory = ArenaPushArrayNoZero(arena, project_memory_size, u8);

        state->cmdBuff.max_size = MEGABYTES(1);
        state->cmdBuff.base_memory = ArenaPushArrayNoZero(arena, state->cmdBuff.max_size, u8);

        PlatformApi.ReadEntireAssetFile = state->PlatformApi.ReadEntireAssetFile = WasmReadEntireAssetFile;

        BeginProfiling();
        global_profiler_arena = SubArena(arena, MEGABYTES(1));
        
        // size_t extra = __builtin_wasm_memory_size(0);
        // print_fmt("%d", (i32)extra);
        global_initialized = true;
    }

    ResetArena(global_profiler_arena);
    profiling_result timings = GatherTimingsAndReset(global_profiler_arena);
    state->profiling_timings = &timings;
    u64 target_fps = 60;
    state->cycle_budget = (u64)(1.0 / (f64)target_fps * (f64)global_profiler.cpu_frequency);

    global_pixels = state->bitBuff.bits;

    for (i32 i = 0; i < height; i++)
    {
        for (i32 j = 0; j < width; j++)
        {
            // Render weird gradient
            //            AABBGGRR
            i32 color = 0xFF000000;
            f32 green_strength = (f32)i / (f32)height;
            i32 green = (i32)((f32)0xFF * green_strength) << 8;
            f32 blue_strength = (f32)j / (f32)width;
            i32 blue = (i32)((f32)0xFF * blue_strength) << 16;
            color |= green;
            color |= blue;

            global_pixels[width*i + j] = color;
        }
    }


    state->bitBuff.width = width;
    state->bitBuff.height = height;
    state->bitBuff.stride = width*sizeof(i32);
    state->delta_time = (f32)delta_time;
    state->input.mouse_x = (i32)mouse_x;
    state->input.mouse_y = (i32)mouse_y;

    BEGIN_TIME_BLOCK("Game Update");
    UpdateProjectSnakeGame(state);
    END_TIME;

    BEGIN_TIME_BLOCK("Render");
    ProcessCommandBuffer_Software(arena, &state->bitBuff, &state->cmdBuff, 0);
    END_TIME;

    u8 *inputs = get_input_buffer_ptr();
    for (u32 i = 0; i < INPUT_KEY_COUNT; i++)
    {
        u8 last_bit = inputs[i] & 1;
        inputs[i] <<= 1;
        inputs[i] += last_bit;
    }
    

    // NOTE: Convert pixel color format and flip y to match what js canvas expects.
    // I don't think we can change the expected pixel format of the js canvas, so we
    // pretty much have to convert pixels ourselves.
    BEGIN_TIME_BLOCK("Convert pixel format");
    for (i32 i = 0; i < (height+1)/2; i++)
    {
        for (i32 j = 0; j < width; j++)
        {
            i32 temp = global_pixels[width*i + j];
            global_pixels[width*i + j] = ConvertColor(global_pixels[width*(height-i-1) + j]);
            global_pixels[width*(height-i-1) + j] = ConvertColor(temp);
        }
    }
    END_TIME;
    
    return global_pixels;
}
