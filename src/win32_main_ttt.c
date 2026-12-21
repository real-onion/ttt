/*
win32_main_ttt.c - win32 entry point
2023-08-10, onion
*/

// #include "ttt.c"
#include "../base/base.h"
#include "platform_interface.h"
#include "simple_math.h"
#include "simple_parser.h"
#include "simple_image.h"
#include "command_buffer.h"

#include "platform_simple_renderer.h"

#include <mmdeviceapi.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <Windowsx.h>

#include <gl/gl.h>

#include "simple_win32_renderer.h"


#include <dsound.h>
#include <math.h>

#define GL_SHADING_LANGUAGE_VERSION 0x8b8c

#define DIRECT_SOUND_CREATE(name) HRESULT WINAPI name(LPCGUID pcGuidDevice, LPDIRECTSOUND *ppDS, LPUNKNOWN pUnkOuter);
typedef DIRECT_SOUND_CREATE(direct_sound_create);

typedef struct win32_replay_buffer win32_replay_buffer;
struct win32_replay_buffer
{
    HANDLE file_handle;
    HANDLE memory_map;
    char filename[MAX_PATH];
    void *memory_block;
};

#define WIN32_STATE_FILE_NAME_COUNT MAX_PATH
typedef struct win32_state win32_state;
struct win32_state
{
    win32_replay_buffer replay_buffers[4];
    void *project_memory_block;
    u64 total_size;
    
    HANDLE record_handle;
    u32 record_index;
    
    HANDLE play_handle;
    u32 play_index;
    
    char exe_file_name[WIN32_STATE_FILE_NAME_COUNT];
    char *one_past_last_slash;
};

static void Win32BuildEXEPathFileName(win32_state *State, char *filename,
                                        u32 dest_count, char *dest)
{
    ConcatSafe((u32)(State->one_past_last_slash - State->exe_file_name), State->exe_file_name,
               CStringLength(filename), filename,
               dest_count, dest);
}

static void Win32GetInputFileLocation(win32_state *State, b32 InputStream, i32 SlotIndex, i32 DestCount, char *Dest)
{
    char Temp[64];
    wsprintf(Temp, "loop_edit_%d_%s.hmi", SlotIndex, (InputStream ? "input" : "state"));
    Win32BuildEXEPathFileName(State, Temp, DestCount, Dest);
}

static win32_replay_buffer *Win32GetReplayBuffer(win32_state *State, u32 Index)
{
    ASSERT(Index > 0);
    ASSERT(Index < ARRAY_LENGTH(State->replay_buffers));
    win32_replay_buffer *Result = &State->replay_buffers[Index];
    return Result;
}

static void Win32BeginRecordingInput(win32_state *State, i32 InputRecordingIndex)
{
    win32_replay_buffer *ReplayBuffer = Win32GetReplayBuffer(State, InputRecordingIndex);
    if (ReplayBuffer->memory_block)
    {
        State->record_index = InputRecordingIndex;

        char FileName[WIN32_STATE_FILE_NAME_COUNT];
        Win32GetInputFileLocation(State, true, InputRecordingIndex, sizeof(FileName), FileName);

        State->record_handle = CreateFileA(FileName, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);

#if 0
        LARGE_INTEGER FilePosition;
        FilePosition.QuadPart = State->TotalSize;
        SetFilePointerEx(State->RecordingHandle, FilePosition, 0, FILE_BEGIN);
#endif

        CopyMemory(ReplayBuffer->memory_block, State->project_memory_block, State->total_size);
    }
}

static void Win32EndRecordingInput(win32_state *State)
{
    CloseHandle(State->record_handle);
    State->record_handle = 0;
    State->record_index = 0;
}

static void Win32BeginInputPlayBack(win32_state *State, int InputPlayingIndex)
{
    win32_replay_buffer *ReplayBuffer = Win32GetReplayBuffer(State, InputPlayingIndex);
    if (ReplayBuffer->memory_block)
    {
        State->play_index = InputPlayingIndex;
        State->play_handle = ReplayBuffer->file_handle;

        char FileName[WIN32_STATE_FILE_NAME_COUNT];
        Win32GetInputFileLocation(State, true, InputPlayingIndex,
                                  sizeof(FileName), FileName);

        State->play_handle = CreateFileA(FileName, GENERIC_READ, 0, 0, OPEN_EXISTING, 0, 0);

#if 0
        LARGE_INTEGER FilePosition;
        FilePosition.QuadPart = State->TotalSize;
        SetFilePointerEx(State->PlaybackHandle, FilePosition, 0, FILE_BEGIN);
#endif

        CopyMemory(State->project_memory_block, ReplayBuffer->memory_block, State->total_size);
    }
}

static void Win32EndInputPlayBack(win32_state *State)
{
    CloseHandle(State->play_handle);
    State->play_handle = 0;
    State->play_index = 0;
}

static void Win32RecordInput(win32_state *State, input_state *NewInput)
{
    DWORD BytesWritten;
    WriteFile(State->record_handle, NewInput, sizeof(*NewInput), &BytesWritten, 0);
}

static void Win32PlayBackInput(win32_state *State, input_state *NewInput)
{
    DWORD BytesRead;
    if (ReadFile(State->play_handle, NewInput, sizeof(*NewInput), &BytesRead, 0))
    {
        if (BytesRead == 0)
        {
            //NOTE: we've hit the end of the stream!
            int PlayingIndex = State->play_index;
            Win32EndInputPlayBack(State);
            Win32BeginInputPlayBack(State, PlayingIndex);
            ReadFile(State->play_handle, NewInput, sizeof(*NewInput), &BytesRead, 0);
        }
    }
}

typedef struct
{
    char *vendor;
    char *renderer;
    char *version;
    char *shading_lang_ver;
    char *extensions;
} OpenGLInfo;

typedef BOOL WINAPI wgl_choose_pixel_format_arb(
    HDC hdc,
    const int *piAttribIList,
    const FLOAT *pfAttribFList,
    UINT nMaxFormats,
    int *piFormats,
    UINT *nNumFormats
);

typedef HGLRC WINAPI wgl_create_context_attribs_arb(
    HDC hDC,
    HGLRC hShareContext,
    const int *attribList
);

typedef const char* WINAPI wgl_get_extensions_string_ext(void);

static wgl_choose_pixel_format_arb *wglChoosePixelFormatARB;
static wgl_create_context_attribs_arb *wglCreateContextAttribsARB;
static wgl_get_extensions_string_ext *wglGetExtensionsStringEXT;

static OpenGLInfo GetGLInfo()
{
    OpenGLInfo info = {};
    info.vendor = (char*)glGetString(GL_VENDOR);
    info.renderer = (char*)glGetString(GL_RENDERER);
    info.version = (char*)glGetString(GL_VERSION);
    // NOTE: GL_SHADING_LANGUAGE_VERSION available since GL 2.0
    if (info.version[0] == '1')
    {
        info.shading_lang_ver = "N/A";
    }
    else
    {
        info.shading_lang_ver = (char*)glGetString(GL_SHADING_LANGUAGE_VERSION);
    }
    //info.extensions = (char*)glGetString(GL_EXTENSIONS); // deprecated
    return info;
}

#define WGL_CONTEXT_MAJOR_VERSION_ARB           0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB           0x2092
#define WGL_CONTEXT_LAYER_PLANE_ARB             0x2093
#define WGL_CONTEXT_FLAGS_ARB                   0x2094
#define WGL_CONTEXT_PROFILE_MASK_ARB            0x9126

#define WGL_CONTEXT_DEBUG_BIT_ARB               0x0001
#define WGL_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB  0x0002

#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB          0x00000001
#define WGL_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB 0x00000002

#define WGL_DRAW_TO_WINDOW_ARB                  0x2001
#define WGL_ACCELERATION_ARB                    0x2003
#define WGL_SUPPORT_OPENGL_ARB                  0x2010
#define WGL_DOUBLE_BUFFER_ARB                   0x2011
#define WGL_PIXEL_TYPE_ARB                      0x2013

#define WGL_TYPE_RGBA_ARB                       0x202B
#define WGL_FULL_ACCELERATION_ARB               0x2027

#define WGL_FRAMEBUFFER_SRGB_CAPABLE_ARB        0x20A9

#define WGL_COLOR_BITS_ARB                      0x2014
#define WGL_RED_BITS_ARB                        0x2015
#define WGL_GREEN_BITS_ARB                      0x2017
#define WGL_BLUE_BITS_ARB                       0x2019
#define WGL_ALPHA_BITS_ARB                      0x201B
#define WGL_DEPTH_BITS_ARB                      0x2022

static void SetWindowPixelFormat(HDC hdc)
{
    i32 suggestion_index = 0;
    UINT numFormats = 0;
        
    if (wglChoosePixelFormatARB)
    {
        const i32 attribList[] =
        {
            WGL_DRAW_TO_WINDOW_ARB, GL_TRUE,
            WGL_SUPPORT_OPENGL_ARB, GL_TRUE,
            WGL_DOUBLE_BUFFER_ARB, GL_TRUE,
            WGL_PIXEL_TYPE_ARB, WGL_TYPE_RGBA_ARB,
            WGL_COLOR_BITS_ARB, 32,
            0, // End
        };

        wglChoosePixelFormatARB(hdc, attribList, 0, 1, &suggestion_index, &numFormats);
    }
    
    if (!numFormats)
    {
        PIXELFORMATDESCRIPTOR desire = {};
        desire.nSize = sizeof(desire);
        desire.nVersion = 1;
        desire.dwFlags = PFD_SUPPORT_OPENGL|PFD_DRAW_TO_WINDOW|PFD_DOUBLEBUFFER;
        desire.iPixelType = PFD_TYPE_RGBA;

        // NOTE: According to Miscrosoft documentation cColorBits should excude the
        // size of alpha (so it should be 24, not 32). In practice, however, DescribePixelFormat
        // reports the closest match to be cColorBits == 32, regardless if we specify 32 or 24 bits.
        desire.cColorBits = 32;
        desire.cAlphaBits = 8;

        //desire.cDepthBits = 24;
        desire.iLayerType = PFD_MAIN_PLANE;

        suggestion_index = ChoosePixelFormat(hdc, &desire);
    }

    PIXELFORMATDESCRIPTOR suggestion;
    DescribePixelFormat(hdc, suggestion_index, sizeof(suggestion), &suggestion);
    SetPixelFormat(hdc, suggestion_index, &suggestion);
}

static void InitOpenGL(HWND hwnd)
{
    // NOTE: https://wikis.khronos.org/opengl/Creating_an_OpenGL_Context_(WGL) for reference

    WNDCLASSA window_class = {};
    window_class.lpfnWndProc = DefWindowProcA;
    window_class.hInstance = GetModuleHandle(0);
    window_class.lpszClassName = "Dummy Window";

    if (RegisterClassA(&window_class))
    {
        HWND dummy_window = CreateWindowExA(
            0,
            window_class.lpszClassName,
            "Dummy",
            0,
            CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
            0,
            0,
            window_class.hInstance,
            0);

        HDC dummy_dc = GetDC(dummy_window);
        SetWindowPixelFormat(dummy_dc);
        HGLRC bootstrap_context = wglCreateContext(dummy_dc);
        if (wglMakeCurrent(dummy_dc, bootstrap_context))
        {
            wglChoosePixelFormatARB = (wgl_choose_pixel_format_arb *)wglGetProcAddress("wglChoosePixelFormatARB");
            wglCreateContextAttribsARB = (wgl_create_context_attribs_arb *)wglGetProcAddress("wglCreateContextAttribsARB");
            wglGetExtensionsStringEXT = (wgl_get_extensions_string_ext *)wglGetProcAddress("wglGetExtensionsStringEXT");

            if (wglGetExtensionsStringEXT)
            {
                char *extensions = (char *)wglGetExtensionsStringEXT();
                int breakpoint = 0;
            }

            wglMakeCurrent(0, 0);
        }
        else
        {
            INVALID_CODE_PATH;
        }

        wglDeleteContext(bootstrap_context);
        ReleaseDC(dummy_window, dummy_dc);
        DestroyWindow(dummy_window);
    }
    
    
    HDC hdc = GetDC(hwnd);
    SetWindowPixelFormat(hdc);

    HGLRC opengl_context = 0;
    if (wglCreateContextAttribsARB)
    {
        int attribs[] =
        {
            WGL_CONTEXT_MAJOR_VERSION_ARB, 3,
            WGL_CONTEXT_MINOR_VERSION_ARB, 3,
            WGL_CONTEXT_PROFILE_MASK_ARB,  WGL_CONTEXT_CORE_PROFILE_BIT_ARB | WGL_CONTEXT_DEBUG_BIT_ARB,
#if 1
            WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB,
#else
            WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
#endif
            0,
        };
        opengl_context = wglCreateContextAttribsARB(hdc, 0, attribs);
    }

    if (!opengl_context)
    {
        opengl_context = wglCreateContext(hdc);
    }
    
    if (wglMakeCurrent(hdc, opengl_context))
    {
#define LOAD_OPENGL_FUNCTION(name) name = (type_##name *)wglGetProcAddress(#name)
        
        LOAD_OPENGL_FUNCTION(glGenVertexArrays);
        LOAD_OPENGL_FUNCTION(glGenBuffers);
        LOAD_OPENGL_FUNCTION(glBindVertexArray);
        LOAD_OPENGL_FUNCTION(glBindBuffer);
        LOAD_OPENGL_FUNCTION(glBufferData);
        LOAD_OPENGL_FUNCTION(glVertexAttribPointer);
        LOAD_OPENGL_FUNCTION(glEnableVertexAttribArray);
        LOAD_OPENGL_FUNCTION(glCreateShader);
        LOAD_OPENGL_FUNCTION(glShaderSource);
        LOAD_OPENGL_FUNCTION(glCompileShader);
        LOAD_OPENGL_FUNCTION(glGetUniformLocation);
        LOAD_OPENGL_FUNCTION(glCreateProgram);
        LOAD_OPENGL_FUNCTION(glAttachShader);
        LOAD_OPENGL_FUNCTION(glLinkProgram);
        LOAD_OPENGL_FUNCTION(glUseProgram);
        LOAD_OPENGL_FUNCTION(glUniform1i);
        LOAD_OPENGL_FUNCTION(glDeleteShader);
        LOAD_OPENGL_FUNCTION(glActiveTexture);
        LOAD_OPENGL_FUNCTION(glGetProgramiv);
        LOAD_OPENGL_FUNCTION(glGetShaderInfoLog);
        LOAD_OPENGL_FUNCTION(glGetShaderiv);
    }
    else
    {
        INVALID_CODE_PATH;
    }
    ReleaseDC(hwnd, hdc);
    
    GetGLInfo();
    
    typedef BOOL WINAPI wgl_swap_interval_ext(int interval);
    wgl_swap_interval_ext *wglSwapIntervalEXT = (wgl_swap_interval_ext*)wglGetProcAddress("wglSwapIntervalEXT");
    if (wglSwapIntervalEXT)
    {
        wglSwapIntervalEXT(1); // enables VSync
    }
    else
    {
        INVALID_CODE_PATH;
    }
}

// NOTE: not made for files bigger than 4GB (ReadFile uses DWORD)
// returns 0 if failed (no memory commited)
u32 Win32ReadWholeFile(char *filename, void **p_)
{
    void *p = *p_;
    LARGE_INTEGER file_size;
    HANDLE file;
    u32 result = 0;
    
    file = CreateFileA(filename, GENERIC_READ, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    
    if (file == INVALID_HANDLE_VALUE)
    {
        return 0;
    }
    
    if (GetFileSizeEx(file, &file_size))
    {
        ASSERT(file_size.QuadPart <= 0xFFFFFFFF);
        DWORD file_size32 = (DWORD)file_size.QuadPart;
        p = VirtualAlloc(0, file_size32, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        
        if (p)
        {
            DWORD bytes_read;
            if (ReadFile(file, p, file_size32, &bytes_read, 0) && bytes_read == file_size32)
            {
                result = bytes_read;
            }
            else
            {
                VirtualFree(p, 0, MEM_RELEASE);
            }
        }
    }
    CloseHandle(file);
    return result;
}

static u32 Win32WriteWholeFile(char *filename, void **p_, size_t bytes_to_write)
{
    void *p = *p_;
    DWORD bytes_written;
    HANDLE file = CreateFileA(filename, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    
    if (file == INVALID_HANDLE_VALUE)
    {
        return 0;
    }
    
    WriteFile(file, p, (DWORD)bytes_to_write, &bytes_written, 0);
    CloseHandle(file);
    return (u32)bytes_written;
}

// static int InitDirectSound(HWND hwnd, int samples_per_size, int buffer_size, LPDIRECTSOUNDBUFFER  *secondary_buffer)
// {
//     HMODULE Library = LoadLibraryA("dsound.dll");
    
//     if (!Library)
//     {
//         // TODO: logging?
//         return -1;
//     }
    
//     direct_sound_create *DirectSoundCreate = (direct_sound_create *)GetProcAddress(Library, "DirectSoundCreate");
//     LPDIRECTSOUND direct_sound;
    
//     if(!SUCCEEDED(DirectSoundCreate(0, &direct_sound, 0)))
//     {
//         // TODO: logging?
//         return -2;
//     }
    
//     if(!SUCCEEDED(direct_sound->SetCooperativeLevel(hwnd, DSSCL_PRIORITY)))
//     {
//         // TODO: logging?
//         return -3;
//     }
    
//     //OutputDebugStringA("Set coop level\n");
//     WAVEFORMATEX wave_format  = {};
//     wave_format.wFormatTag = WAVE_FORMAT_PCM;
//     wave_format.nChannels = 2;
//     wave_format.nSamplesPerSec = samples_per_size;
//     wave_format.wBitsPerSample = 16;
//     wave_format.nBlockAlign = wave_format.nChannels * wave_format.wBitsPerSample / 8;
//     wave_format.nAvgBytesPerSec = wave_format.nSamplesPerSec * wave_format.nBlockAlign;
    
//     DSBUFFERDESC buffer_desc = {};
//     buffer_desc.dwSize = sizeof(buffer_desc);
//     buffer_desc.dwFlags = DSBCAPS_PRIMARYBUFFER;
//     LPDIRECTSOUNDBUFFER  primary_buffer;
    
//     if(!SUCCEEDED(direct_sound->CreateSoundBuffer(&buffer_desc, &primary_buffer, 0)))
//     {
//         // TODO: logging?
//         return -4;
//     }
//     if(!SUCCEEDED(primary_buffer->SetFormat(&wave_format)))
//     {
//         // TODO: logging?
//         return -5;
//     }
    
//     DSBUFFERDESC sec_buffer_desc = {};
//     sec_buffer_desc.dwSize = sizeof(sec_buffer_desc);
//     sec_buffer_desc.dwFlags = 0;
//     sec_buffer_desc.dwBufferBytes = buffer_size;
//     sec_buffer_desc.lpwfxFormat = &wave_format;
//     //LPDIRECTSOUNDBUFFER  secondary_buffer;
    
//     if(!SUCCEEDED(direct_sound->CreateSoundBuffer(&sec_buffer_desc, secondary_buffer, 0)))
//     {
//         // TODO: logging?
//         return -6;
//     }
//     //OutputDebugStringA("Direct sound initiated\n");
    
//     return 0;
// }

static f32 W32CalculateDeltaTime(u64 s, u64 e, LONGLONG pcfreq)
{
    f32 res = (f32)(e - s) / pcfreq;
    return res;
}

static u64 W32GetPerfCounter()
{
    LARGE_INTEGER li;
    QueryPerformanceCounter(&li);
    return li.QuadPart;
}

typedef struct
{
    i32 samples_per_second;
    i32 bytes_per_sample;
    i32 sound_buffer_size;
    f32 t_sin;
    i32 latency_sample_count;
    i32 tone_hz;
    i32 tone_amplitude;
    i32 wave_period;
    //i32 half_wave_period;
    u32 running_sample_index;
    
    f32 *samples;
    i32 num_samples;
} SoundWaveInfo;

// static void ZeroSoundBuffer(LPDIRECTSOUNDBUFFER sound_buffer, SoundWaveInfo *sound, DWORD lock_offset, DWORD bytes_to_lock)
// {
//     void *region1;
//     DWORD region1_size;
//     void *region2;
//     DWORD region2_size;

//     if(SUCCEEDED(sound_buffer->Lock(
//             lock_offset,
//             bytes_to_lock,
//             &region1, &region1_size,
//             &region2, &region2_size,
//             0
//         )))
//     {
//         i16 *sample_out = (i16*)region1;
//         for(u32 i = 0; i < region1_size / sound->bytes_per_sample; i++)
//         {
//             i16 value = 0;
//             *sample_out++ = value;
//             *sample_out++ = value;
//             sound->running_sample_index++;
//         }

//         sample_out = (i16*)region2;
//         for(u32 i = 0; i < region2_size / sound->bytes_per_sample; i++)
//         {
//             i16 value = 0;
//             *sample_out++ = value;
//             *sample_out++ = value;
//             sound->running_sample_index++;
//         }

//         sound_buffer->Unlock(region1, region1_size, region2, region2_size);
//     }
// }

// static void FillDirectSoundBuffer(LPDIRECTSOUNDBUFFER sound_buffer, SoundWaveInfo *sound, DWORD lock_offset, DWORD bytes_to_lock, PlatformSoundBuffer &soundBuff)
// {
//     void *region1;
//     DWORD region1_size;
//     void *region2;
//     DWORD region2_size;

//     if (SUCCEEDED(sound_buffer->Lock(
//             lock_offset,
//             bytes_to_lock,
//             &region1, &region1_size,
//             &region2, &region2_size,
//             0
//         )))
//     {
//         int idx = 0;
//         int16_t *sample_out = (int16_t*)region1;
//         for (u32 i = 0; i < region1_size / sound->bytes_per_sample; i++)
//         {
//             int16_t value = ((int16_t*)(soundBuff.buffer))[idx++];
//             *sample_out++ = value;
//             value = ((int16_t*)(soundBuff.buffer))[idx++];
//             *sample_out++ = value;
//             sound->running_sample_index++;
//         }

//         sample_out = (i16*)region2;
//         for (u32 i = 0; i < region2_size / sound->bytes_per_sample; i++)
//         {
//             i16 value = ((i16*)(soundBuff.buffer))[idx++];
//             *sample_out++ = value;
//             value = ((i16*)(soundBuff.buffer))[idx++];
//             *sample_out++ = value;
//             sound->running_sample_index++;
//         }

//         sound_buffer->Unlock(region1, region1_size, region2, region2_size);
//     }
// }

inline FILETIME Win32GetLastWriteTime(u8 *fileName)
{
    FILETIME result = {};
    WIN32_FIND_DATA find_data;
    HANDLE handle = FindFirstFileA((LPSTR)fileName, &find_data);
    if (handle != INVALID_HANDLE_VALUE)
    {
        result = find_data.ftLastWriteTime;
        FindClose(handle);
    }
    return result;
}

typedef struct
{
    HMODULE project_dll;
    FILETIME dll_last_write_time;
    b32 is_valid;
    update_project_function *UpdateFunc;
} Project;

static Project Win32LoadProject(u8 *dll_name, u8 *dll_temp_name)
{
    Project result = {};
    result.dll_last_write_time = Win32GetLastWriteTime(dll_name);
    
    // CopyFile("hot_reload.dll", "hot_reload_temp.dll", FALSE);
    CopyFileA((LPCSTR)dll_name, (LPCSTR)dll_temp_name, FALSE);
    HMODULE library = LoadLibraryA((LPCSTR)dll_temp_name);
    
    if (library)
    {
        result.UpdateFunc = (update_project_function*)(GetProcAddress(library, "UpdateProject"));
        result.is_valid = result.UpdateFunc ? true : false;
        ASSERT(result.is_valid);
        result.project_dll = library;
    }
    
    return result;
}

static void Win32UnloadProject(Project *project)
{
    if (project->project_dll)
    {
        FreeLibrary(project->project_dll);
        project->project_dll = 0;
    }
    
    project->UpdateFunc = 0;
    project->is_valid = 0;
}

static void Win32GetEXEFullPath(win32_state *State)
{
    DWORD SizeOfFilename = GetModuleFileNameA(0, State->exe_file_name, sizeof(State->exe_file_name));
    State->one_past_last_slash = State->exe_file_name;
    for (char *Scan = State->exe_file_name; *Scan; ++Scan)
    {
        if (*Scan == '\\')
        {
            State->one_past_last_slash = Scan + 1;
        }
    }
}

static PLATFORM_READ_ENTIRE_ASSET_FILE(Win32ReadEntireAssetFile)
{
    string contents = {};

    string asset_dir = STRING("../assets/");

    // TODO: check correctness of the file path? (no extra slashes)    
    string complete_path = Concat(arena, asset_dir, filename);

    const char *complete_path_cstr = StringToCString(arena, complete_path);
    
    HANDLE file = CreateFileA(
        (LPCSTR)complete_path_cstr,
        GENERIC_READ,
        FILE_SHARE_READ,
        0,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        0
    );

    if (file != INVALID_HANDLE_VALUE)
    {
        LARGE_INTEGER size;
        if (GetFileSizeEx(file, &size))
        {
            u64 bytes_read_total = 0;
            u32 bytes_read = 0;
            contents.data = ArenaPushArray(arena, size.QuadPart, u8);
            while (bytes_read_total < (u64)size.QuadPart)
            {
                u64 remaining = (size_t)size.QuadPart - bytes_read_total;
                DWORD to_read = (remaining > 0xFFFFFFFFu) ? 0xFFFFFFFFu : (DWORD)remaining;

                if (!ReadFile(file, (BYTE *)contents.data + bytes_read_total, to_read,
                              (LPDWORD)&bytes_read, 0))
                {
                    break;
                }

                if (bytes_read == 0)
                {
                    break;
                }

                bytes_read_total += bytes_read;
            }
            contents.count = bytes_read;

            ASSERT(size.QuadPart == bytes_read);

            CloseHandle(file);
        }
    }

    return contents;
}

static void TestWorkQueue(PlatformWorkQueue *queue)
{
    PushString(queue, " A0");
    PushString(queue, " A1");
    PushString(queue, " A2");
    PushString(queue, " A3");
    PushString(queue, " A4");
    PushString(queue, " A5");
    PushString(queue, " A6");
    PushString(queue, " A7");
    PushString(queue, " A8");
    PushString(queue, " A9");
    
    PushString(queue, "B0");
    PushString(queue, "B1");
    PushString(queue, "B2");
    PushString(queue, "B3");
    PushString(queue, "B4");
    PushString(queue, "B5");
    PushString(queue, "B6");
    PushString(queue, "B7");
    PushString(queue, "B8");
    PushString(queue, "B9");
    
    W32CompleteAllWork(queue);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow)
{
    global_running = true;
    
    u64 main_arena_size = MEGABYTES(500);
    void *main_arena_base = VirtualAlloc(0, main_arena_size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    MemoryArena main_arena = Arena(main_arena_size, main_arena_base);
    
    W32ThreadInfo thread_infos[2];
    i32 initialCount = 0;
    i32 threadCount = ARRAY_LENGTH(thread_infos);
    
    HANDLE semaphore = CreateSemaphoreExA(0, initialCount, threadCount, 0, 0, SEMAPHORE_ALL_ACCESS);
    
    PlatformWorkQueue queue = {};
    queue.semaphore_handle = semaphore;
    
    for (i32 i = 0; i < threadCount; i++)
    {
        W32ThreadInfo *info = thread_infos + i;
        info->queue = &queue;
        HANDLE thread_handle = CreateThread(0, 0, ThreadProc, info, 0, 0);
        CloseHandle(thread_handle);
    }
    
    //TestWorkQueue(&queue);

    
    MMRESULT tbp = timeBeginPeriod(1);
    ASSERT(tbp == TIMERR_NOERROR);
    
    LARGE_INTEGER counter_per_sec;
    QueryPerformanceFrequency(&counter_per_sec);
    
    SharedState shared_state = {};
    i32 screenWidth = 700;
    i32 screenHeight = 700;
    ResizePlatformBitBuffer(&shared_state.bitBuff, screenWidth, screenHeight);
    
    // shared_state.screen_mode = SCREEN_MODE_BORDERLESS_FULLSCREEN;
    shared_state.screen_mode = SCREEN_MODE_WINDOWED;
    shared_state.cmdBuff.max_size = MEGABYTES(200);
    shared_state.cmdBuff.base_memory = ArenaPushArrayNoZero(&main_arena, shared_state.cmdBuff.max_size, u8);
    shared_state.texture_count = 2;
    shared_state.platform_add_entry = W32AddWorkEntry;
    shared_state.platform_complete_all_work = W32CompleteAllWork;
    shared_state.high_priority_queue = &queue;
    shared_state.PlatformApi.ReadEntireAssetFile = Win32ReadEntireAssetFile;
    
    // Provide memory for the project
    shared_state.project_memory = ArenaPushArrayNoZero(&main_arena, MEGABYTES(20), u8);
    shared_state.transient_storage = ArenaPushArrayNoZero(&main_arena, MEGABYTES(10), u8);
    
    win32_state win32_state = {};
    Win32GetEXEFullPath(&win32_state);
    win32_state.total_size = shared_state.project_memory_size;
    win32_state.project_memory_block = shared_state.project_memory;

    
    for (i32 ReplayIndex = 0; ReplayIndex < ARRAY_LENGTH(win32_state.replay_buffers); ++ReplayIndex)
    {
        win32_replay_buffer *ReplayBuffer = &win32_state.replay_buffers[ReplayIndex];

        Win32GetInputFileLocation(&win32_state, false, ReplayIndex,
        						  sizeof(ReplayBuffer->filename), ReplayBuffer->filename);

        ReplayBuffer->file_handle = CreateFileA(ReplayBuffer->filename, GENERIC_WRITE | GENERIC_READ, 0, 0, CREATE_ALWAYS, 0, 0);

        LARGE_INTEGER MaxSize;
        MaxSize.QuadPart = win32_state.total_size;
        ReplayBuffer->memory_map = CreateFileMappingA(ReplayBuffer->file_handle, 0,
        											 PAGE_READWRITE, MaxSize.HighPart, MaxSize.LowPart, 0);

        ReplayBuffer->memory_block = MapViewOfFile(ReplayBuffer->memory_map,
        										  FILE_MAP_ALL_ACCESS, 0, 0, win32_state.total_size);

        if (ReplayBuffer->memory_block)
        {
        }
        else
        {
            //TODO: diagnostic
        }
    }
    
    
    DWORD window_styles = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
    
    RECT window_rect = {0, 0, shared_state.bitBuff.width, shared_state.bitBuff.height};
    AdjustWindowRectEx(&window_rect, window_styles, 0, 0);
    
    // Register the window class.
    const char CLASS_NAME[]  = "Main Window Class";
    
    WNDCLASSA wc = {};

    wc.lpfnWndProc   = WindowProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = CLASS_NAME;
	wc.style = CS_OWNDC; // window must have CS_OWNDC for OpenGL
	wc.hCursor = LoadCursor(0, IDC_ARROW);

    RegisterClass(&wc);

    // Create the window.

    HWND hwnd = CreateWindowEx(
        0,                              // Optional window styles.
        CLASS_NAME,                     // Window class
        "Onion Software",               // Window text
        window_styles,            		// Window style

        // position and size
        100, 100, window_rect.right - window_rect.left, window_rect.bottom - window_rect.top,

        0,       // Parent window    
        0,       // Menu
        hInstance,  // Instance handle
        0);        // Additional application data

    ASSERT(hwnd);
    InitOpenGL(hwnd);

    SetWindowLongPtrW(
        hwnd,
        GWLP_USERDATA,
        (LONG_PTR)&shared_state
    );

    //PlatformGoBorderlessFullscreen(&shared_state);
    
    // Sound stuff
    // LPDIRECTSOUNDBUFFER sound_buffer;
    // SoundWaveInfo sound = {};
    // sound.samples_per_second = 48000;
    // sound.latency_sample_count = sound.samples_per_second / 8;
    // sound.bytes_per_sample = 4;
    // sound.sound_buffer_size = sound.samples_per_second * sound.bytes_per_sample;
    // sound.tone_hz = 256*2;
    // sound.tone_amplitude = 3000;
    // sound.wave_period = sound.samples_per_second / sound.tone_hz;
    
    // sound.running_sample_index = 0;
    // InitDirectSound(hwnd, sound.samples_per_second, sound.sound_buffer_size, sound_buffer);
    // ZeroSoundBuffer(sound_buffer, &sound, 0, sound.sound_buffer_size);
    //sound_buffer->Play(0, 0, DSBPLAY_LOOPING);
    
    // Frame timing
    u64 prev_counter = W32GetPerfCounter();
    u64 prev_cycle_counter = __rdtsc();
    
    shared_state.soundBuff.buffer = ArenaPushArrayNoZero(&main_arena, 48000, i32);

    Project project = {};

    BeginProfiling();
    MemoryArena *profiler_arena = SubArena(&main_arena, MEGABYTES(1));

    // Run the message loop.
    MSG msg = {};
    while (global_running)
    {
        ResetArena(profiler_arena);
        profiling_result timings = GatherTimingsAndReset(profiler_arena);
        shared_state.profiling_timings = &timings;
        u64 target_fps = 60;
        shared_state.cycle_budget = (u64)(1.0 / (f64)target_fps * (f64)global_profiler.cpu_frequency);

        BEGIN_TIME_BLOCK("Input processing");
        
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
            {
                global_running = false;
                break;
            }
            
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        
        // Project state saving/loading
        char *save_file_name = "project_state.tst";
        if (KeyWasPressed(&shared_state.input, INPUT_F5))
        {
            Win32WriteWholeFile(save_file_name, shared_state.project_memory, shared_state.project_memory_size);
        }
        if (KeyWasPressed(&shared_state.input, INPUT_F6))
        {
            Win32ReadWholeFile(save_file_name, shared_state.project_memory);
        }
        if (KeyWasPressed(&shared_state.input, INPUT_F7))
        {
            if (win32_state.play_index == 0)
            {
                if (win32_state.record_index == 0)
                {
                    Win32BeginRecordingInput(&win32_state, 1);
                }
                else
                {
                    Win32EndRecordingInput(&win32_state);
                    Win32BeginInputPlayBack(&win32_state, 1);
                }
            }
            else
            {
                Win32EndInputPlayBack(&win32_state);
            }
        }
        
        if (win32_state.record_index)
        {
            Win32RecordInput(&win32_state, &shared_state.input);
        }

        if (win32_state.play_index)
        {
            Win32PlayBackInput(&win32_state, &shared_state.input);
        }
        
        // DWORD play_cursor;
        // DWORD write_cursor;
        // DWORD lock_offset = 0;
        // DWORD bytes_to_lock = 0;
        // DWORD target_cursor;
        
        // if (SUCCEEDED(sound_buffer->GetCurrentPosition(&play_cursor, &write_cursor)))
        // {
        //     lock_offset = sound.running_sample_index * sound.bytes_per_sample % sound.sound_buffer_size;
        //     target_cursor = (play_cursor + sound.latency_sample_count * sound.bytes_per_sample) % sound.sound_buffer_size;
        //     if (lock_offset > target_cursor)
        //     {
        //         bytes_to_lock = sound.sound_buffer_size - lock_offset + target_cursor;
        //     }
        //     else
        //     {
        //         bytes_to_lock = target_cursor - lock_offset;
        //     }
        //     //FillSoundBuffer(sound_buffer, &sound, lock_offset, bytes_to_lock);
        //     shared_state.soundBuff.samples_to_fill = bytes_to_lock / sound.bytes_per_sample;
        // }
        // else
        // {
        //     ASSERT(!"GetCurrentPosition failed!");
        // }
        
        
        u8 *dll_name = (u8*)"hot_reload.dll";
        u8 *dll_name_temp = (u8*)"hot_reload_temp.dll";
        FILETIME new_dll_write_time = Win32GetLastWriteTime(dll_name);
        if (CompareFileTime(&project.dll_last_write_time, &new_dll_write_time) != 0)
        {
            Win32UnloadProject(&project);
            project = Win32LoadProject(dll_name, dll_name_temp);
            shared_state.hot_reloaded = true;
            OutputDebugStringA("New DLL loaded!");
        }
        
        //shared_state.soundBuff.samples_to_fill = 0;
        ClearCommandBuffer(&shared_state.cmdBuff);

        END_TIME;
        
        BEGIN_TIME_BLOCK("Game Update");
        
        project.UpdateFunc(&shared_state);
        
        END_TIME;

        shared_state.hot_reloaded = false;
        
        BEGIN_TIME_BLOCK("Render");
        //ZeroSoundBuffer(sound_buffer, &sound, 0, sound.sound_buffer_size);
        HDC hdc = GetDC(hwnd);
        if (!KeyIsDown(&shared_state.input, INPUT_F2))
        {
            ProcessCommandBuffer_Software(&main_arena, &shared_state.bitBuff, &shared_state.cmdBuff, &queue);
            /*int res = StretchDIBits(
              hdc,
              0,
              0,
              shared_state.client_width,
              shared_state.client_height,
              0,
              0,
              shared_state.bitBuff->width,
              shared_state.bitBuff->height,
              shared_state.bitBuff->bits,
              (BITMAPINFO*)(shared_state.bitBuff->info),
              DIB_RGB_COLORS,
              SRCCOPY    			);
            SwapBuffers(hdc);*/
            PlatformUpdateDisplay(hdc, &shared_state, shared_state.bitBuff.width, shared_state.bitBuff.height);
        }
        else
        {
            ProcessCommandBuffer_OpenGL(&shared_state.bitBuff, &shared_state.cmdBuff);
            SwapBuffers(hdc);
        }
        ReleaseDC(hwnd, hdc);

        END_TIME;
        
        // FillDirectSoundBuffer(sound_buffer, &sound, lock_offset, bytes_to_lock, shared_state.soundBuff);
        
        
        for (int i = 0; i < INPUT_KEY_COUNT; i++)
        {
            u8 last_input = shared_state.input.keys[i] & 1;
            shared_state.input.keys[i] <<= 1;
            shared_state.input.keys[i] += last_input;
        }
        
        // Timing
        u64 counter_before_sleep = W32GetPerfCounter();
        f32 elapsed_ms_before_sleep = 1000.0f * W32CalculateDeltaTime(prev_counter, counter_before_sleep, counter_per_sec.QuadPart);

        int ms_to_sleep = 0;
        u32 max_fps = 60;
        if (max_fps > 0)
        {
            f32 sec_per_frame = 1.0f / max_fps;
            if (elapsed_ms_before_sleep < sec_per_frame * 1000.0f)
            {
                ms_to_sleep = (int)(sec_per_frame*1000.0f - elapsed_ms_before_sleep);
                
                if (ms_to_sleep > 0)
                {
                    //Sleep(ms_to_sleep);
                }
            }
            else
            {
                //OutputDebugStringA("too slow!\n");
            }
        }
        
        u64 current_cycle_counter = __rdtsc();
        u64 current_counter = W32GetPerfCounter();

        i64 counter_elapsed = current_counter - prev_counter;
        u64 cycles_elapsed = current_cycle_counter - prev_cycle_counter;

        
        f32 fps = (f32)counter_per_sec.QuadPart / counter_elapsed;
        f32 mega_cycles_per_frame = (f32)cycles_elapsed / (1000.0f * 1000.0f);
        
        
        f32 elapsed_ms = 1000.0f * W32CalculateDeltaTime(prev_counter, W32GetPerfCounter(), counter_per_sec.QuadPart);
        shared_state.delta_time = elapsed_ms / 1000.0f;
        
        // char Buffer[256];
        //sprintf_s(Buffer, "ms b4 sleep: %.2f, ms/f: %.2f, sleep: %d,  fps: %.2f,  mc/f: %.2f\n", elapsed_ms_before_sleep, elapsed_ms, ms_to_sleep, fps, mega_cycles_per_frame);
        // OutputDebugStringA(Buffer);
        
        prev_counter = current_counter;
        prev_cycle_counter = current_cycle_counter;
    }
    
    // TODO: on exit audio ends abruptly causing unpleasant scratch
    //sound_buffer->Stop();

    return 0;
}
