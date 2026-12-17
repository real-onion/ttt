//
// platform_interface.h - defines functions or "services" that platform
// layer offers for platform-independent layer to use
// 2024-01-01, onion
//

// figure out if SIMD is supported
#ifdef _MSC_VER // ms compiler is being used
#define USING_SIMD_SSE 1
#else // assume it's clang?
#ifdef __ARM_NEON
#define USING_SIMD_NEON 1
#endif //__ARM_NEON
#endif //_MSC_VER

#define INPUT_KEY_COUNT 300

typedef struct
{
    u32 cmd_count;
    u8 *base_memory;
    u32 max_size;
    u32 used;
} CommandBuffer;

typedef enum InputCode InputCode;
enum InputCode
{
    INPUT_MOUSE1 = 0x01,
    INPUT_MOUSE2 = 0x02,
    INPUT_LEFT  = 0x25,
    INPUT_UP    = 0x26,
    INPUT_RIGHT = 0x27,
    INPUT_DOWN  = 0x28,
    INPUT_F1 = 0x70,
    INPUT_F2,
    INPUT_F3,
    INPUT_F4,
    INPUT_F5,
    INPUT_F6,
    INPUT_F7,
    INPUT_F8,
    INPUT_F9,
    INPUT_F10,
    INPUT_F11,
    INPUT_F12,
    INPUT_LSHIFT = 0xA0,
};

typedef enum ScreenMode ScreenMode;
enum ScreenMode
{
    SCREEN_MODE_WINDOWED = 0,
    SCREEN_MODE_FULLSCREEN = 1,
    SCREEN_MODE_BORDERLESS_FULLSCREEN = 2,
};

typedef struct PlatformWorkQueue PlatformWorkQueue;
typedef struct SharedState SharedState;
struct PlatformWorkQueue;
struct SharedState;

#define UPDATE_PROJECT_FUNCTION(name) void name(SharedState *state)
typedef UPDATE_PROJECT_FUNCTION(update_project_function);

// Functions to be implemented by the OS abstraction layer

#define PLATFORM_WORK_QUEUE_CALLBACK(name) void name(PlatformWorkQueue *queue, void *data)
typedef PLATFORM_WORK_QUEUE_CALLBACK(platform_work_queue_callback);

typedef void PlatformAddWorkEntry(PlatformWorkQueue *q, platform_work_queue_callback *callback, void *data);
typedef void PlatformCompleteAllWork(PlatformWorkQueue *q);

#define PLATFORM_READ_ENTIRE_ASSET_FILE(name) string name(MemoryArena *arena, string filename)
typedef PLATFORM_READ_ENTIRE_ASSET_FILE(platform_read_entire_asset_file);

typedef struct platform_api platform_api;
struct platform_api
{
    platform_read_entire_asset_file *ReadEntireAssetFile;
};

typedef struct PlatformBitBuffer PlatformBitBuffer;
struct PlatformBitBuffer
{
    i32 width;
    i32 height;
    i32 stride;
    void *bits;
    void *info;
    b32 is_top_to_bottom; // TODO: is this redundant?
};

typedef struct PlatformSoundBuffer PlatformSoundBuffer;
struct PlatformSoundBuffer
{
    void *buffer;
    i32 samples_per_sec;
    i32 sample_size;
    i32 num_channels;
    
    i32 samples_to_fill;
};

typedef struct touch_pos touch_pos;
struct touch_pos
{
    f32 x;
    f32 y;
    f32 pressure;
};
typedef struct input_state input_state;
struct input_state
{
    u8 keys[INPUT_KEY_COUNT];
    i32 mouse_x;
    i32 mouse_y;

    // TODO: touch support?
    // u32 touch_count;
    // touch_pos touch[10];
    
    // TODO: add controller input?
};

struct SharedState
{
    PlatformBitBuffer bitBuff;
    PlatformSoundBuffer soundBuff;
       
    void *project_memory;
    u64 project_memory_size;
    b32 project_memory_is_init;

    b32 hot_reloaded;
    
    u64 transient_storage_size;
    void *transient_storage;
    
    f32 delta_time;
    
    input_state input;
    
    i32 screen_mode;
    
    b32 is_accelerometer_active;
    b32 is_gyroscope_active;
    f32 rot_vec_values[4];
    
    CommandBuffer cmdBuff;
    i32 texture_count;

    profiling_result *profiling_timings;

    platform_api PlatformApi;
    
    PlatformWorkQueue *high_priority_queue;
    PlatformAddWorkEntry *platform_add_entry;
    PlatformCompleteAllWork *platform_complete_all_work;
    
    // PlatformReadWholeFile *platform_read_whole_file;
    // PlatformWriteWholeFile *platform_write_whole_file;
    // PlatformFreeFileMemory *platform_free_file_memory;

    u64 cycle_budget;
};

// TODO: move to a seperate file
//
// Input
//

static b32 KeyIsDown(input_state *input, u32 key)
{
	b32 result = (input->keys[key] & 1) == 1;
	return result;
}

static b32 KeyIsUp(input_state *input, u32 key)
{
	b32 result = (input->keys[key] & 1) == 0;
	return result;
}

static b32 KeyWasPressed(input_state *input, u32 key)
{
	b32 result = (input->keys[key] & 0b11) == 0b01;
	return result;
}

static b32 KeyWasReleased(input_state *input, u32 key)
{
	b32 result = (input->keys[key] & 0b11) == 0b10;
	return result;
}
