// android_main_ttt.c - main file for the c++ android app

#include "../../src/ttt.c"

#include "../../src/platform_simple_renderer.h"

#include <jni.h>

#include <android/log.h>
#include <android/asset_manager.h>
#include <android_native_app_glue.h>
#include <android/window.h>

#include <sys/mman.h>
#include <unistd.h>
#include <time.h>

#define LOG(...) ((void)__android_log_print(ANDROID_LOG_ERROR, "!NATIVE DEBUG!", __VA_ARGS__))

AAssetManager *global_asset_manager;

typedef struct android_app android_app;
typedef struct android_poll_source android_poll_source;

typedef struct android_state android_state;
struct android_state
{
    android_app *app;
    SharedState state;
};

static b32 global_running;

static PLATFORM_READ_ENTIRE_ASSET_FILE(AndroidReadEntireAssetFile)
{
    string result = {};

    const char *filename_cstr = StringToCString(arena, filename);

    AAsset *asset = AAssetManager_open(global_asset_manager, filename_cstr, AASSET_MODE_BUFFER);

    if (asset)
    {
        u32 size = AAsset_getLength(asset);
        result.count = size;
        result.data = ArenaPushArrayNoZero(arena, size, u8);
        u8 *buffer = (u8*)AAsset_getBuffer(asset);
        for (u32 i = 0; i < size; i++)
        {
            result.data[i] = buffer[i];
        }
        // TODO: We could just never close the asset and expose the asset buffer
        // pointer to the platfrom-independent layer instead of copying data,
        // couldn't we? Something to consider sometime later
        AAsset_close(asset);
    }
    
    return result;
}

static b32 HandleInput(android_app *app, AInputEvent *event)
{
    b32 handled = false;
    
    android_state *AndroidState = (android_state *)app->userData;
    if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_MOTION)
    {
        // TODO: Actual touch controls! These emulate mouse input for now
        AndroidState->state.input.mouse_x = AMotionEvent_getX(event, 0);
        AndroidState->state.input.mouse_y = AndroidState->state.bitBuff.height-AMotionEvent_getY(event, 0);
        if (AKeyEvent_getAction(event) == AKEY_EVENT_ACTION_DOWN)
        {
           AndroidState->state.input.keys[INPUT_MOUSE1] <<= 1;
           AndroidState->state.input.keys[INPUT_MOUSE1] += 1;
        }
        else if (AKeyEvent_getAction(event) == AKEY_EVENT_ACTION_UP)
        {
            AndroidState->state.input.keys[INPUT_MOUSE1] <<= 1;
        }

        // TODO: touch support?
        // size_t count = AMotionEvent_getPointerCount(event);
        // count = MIN(count, ARRAY_LENGTH(AndroidState->state.input.touch));
        
        // AndroidState->state.input.touch_count = count;
        // for (size_t i = 0; i < count; ++i)
        // {
        //     i32 id = AMotionEvent_getPointerId(event, i);
        //     ASSERT(id < ARRAY_LENGTH(AndroidState->state.input.touch));
        //     f32 x = AMotionEvent_getX(event, i);
        //     f32 y = AMotionEvent_getY(event, i);
        //     f32 pressure = AMotionEvent_getPressure(event, i);

        //     AndroidState->state.input.touch[id] = ;
        // }
        
        handled = true;
    }
    
    return handled;
}

static void HandleCmd(android_app *app, i32 cmd)
{
    android_state *AndroidState = (android_state *)app->userData;
    switch (cmd)
    {
        case APP_CMD_INIT_WINDOW:
        {
            if (AndroidState->app->window)
            {
				global_running = true;
            }
        } break;

        case APP_CMD_TERM_WINDOW:
        {
            global_running = false;
        } break;
        
        case APP_CMD_GAINED_FOCUS:
        {
            global_running = true;
        } break;

        case APP_CMD_LOST_FOCUS:
        {
            global_running = false;
        } break;
    }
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

void android_main(android_app *app)
{
    global_running = true;
    
    u32 arena_size = MEGABYTES(100);
    size_t page_size = (size_t)(sysconf(_SC_PAGESIZE));
    size_t rounded_arena_size = (arena_size + page_size - 1) & ~(page_size - 1);
    void *arena_memory = mmap(0, rounded_arena_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    ASSERT(arena_memory != MAP_FAILED);
    MemoryArena arena = Arena(rounded_arena_size, arena_memory);

    global_asset_manager = app->activity->assetManager;
       
    android_state AndroidState = {};
    
    ANativeActivity_setWindowFlags(app->activity, AWINDOW_FLAG_KEEP_SCREEN_ON, 0);
       
    SharedState *state = &AndroidState.state;
    PlatformApi.ReadEntireAssetFile = state->PlatformApi.ReadEntireAssetFile = AndroidReadEntireAssetFile;
    state->project_memory = ArenaPushArrayNoZero(&arena, MEGABYTES(20), u8);
    state->cmdBuff.max_size = MEGABYTES(10);
    state->cmdBuff.base_memory = ArenaPushArrayNoZero(&arena, state->cmdBuff.max_size, u8);
    
    app->userData = &AndroidState;
    app->onAppCmd = HandleCmd;
    app->onInputEvent = HandleInput;
    AndroidState.app = app;

    timespec curr_time;
    clock_gettime(CLOCK_MONOTONIC, &curr_time);
    timespec prev_time = curr_time;


    BeginProfiling();
    MemoryArena *profiler_arena = SubArena(&arena, MEGABYTES(1));
    
    for (;;)
    {
        ResetArena(profiler_arena);
        profiling_result timings = GatherTimingsAndReset(profiler_arena);
        state->profiling_timings = &timings;
        u64 target_fps = 30;
        state->cycle_budget = (u64)(1.0 / (f64)target_fps * (f64)global_profiler.cpu_frequency);
        
        i32 ident;
        i32 events;
        android_poll_source *source;

        BEGIN_TIME_BLOCK("Input processing");
        while ((ident=ALooper_pollOnce(global_running ? 0 : -1, 0, &events, (void**)&source)) >= 0)
        {
            if (source)
            {
                source->process(app, source);
            }

            if (app->destroyRequested)
            {
                return;
            }
        }
        END_TIME;
        ANativeWindow_Buffer native_screen;
        if (global_running &&
            app->window &&
            !ANativeWindow_lock(app->window, &native_screen, 0))
        {
            PlatformBitBuffer* p = &state->bitBuff;
            p->bits = native_screen.bits;
            p->width = native_screen.width;
            p->height = native_screen.height;
            // NOTE: native_screen.stride stores number of _pixels_, not byte offset
            p->stride = native_screen.stride * sizeof(i32);

            //LOG("%d, %d, %d\n", p->width, p->height, p->stride);
            
            BEGIN_TIME_BLOCK("Game Update");
            UpdateProjectSnakeGame(state);
            END_TIME;

            BEGIN_TIME_BLOCK("Render");
            ProcessCommandBuffer_Software(&arena, &state->bitBuff, &state->cmdBuff, 0);
            END_TIME;
            
            BEGIN_TIME_BLOCK("Update Display");
            i32 *bits = ((int *)(p->bits));
            i32 height = p->height;
            i32 width = p->width;
            i32 stride = p->stride/4;
            for (i32 i = 0; i < (height+1)/2; i++)
            {
                for (i32 j = 0; j < width; j++)
                {
                    i32 temp = bits[stride*i + j];
                    bits[stride*i + j] = ConvertColor(bits[stride*(height-i-1) + j]);
                    bits[stride*(height-i-1) + j] = ConvertColor(temp);
                }
            }
            
            ANativeWindow_unlockAndPost(app->window);
            END_TIME;
        }

        u8 *inputs = state->input.keys;
        for (u32 i = 0; i < INPUT_KEY_COUNT; i++)
        {
            u8 last_bit = inputs[i] & 1;
            inputs[i] <<= 1;
            inputs[i] += last_bit;
        }

        clock_gettime(CLOCK_MONOTONIC, &curr_time);
        u64 elapsed_ns = (curr_time.tv_sec - prev_time.tv_sec) * 1000000000LL + (curr_time.tv_nsec - prev_time.tv_nsec);
        state->delta_time = (f32)elapsed_ns / 1000000000.0f;
        prev_time = curr_time;
    }
}
