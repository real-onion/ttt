/*
simple_win32_renderer.h - (Windows specific) core of all smaller projects that draws things on the screen
2023-08-09, onion
*/

static b32 global_running;

typedef ptrdiff_t GLsizeiptr;
typedef char GLchar;

#define GL_CLAMP_TO_EDGE 0x812F
#define GL_BGRA 0x80E1

#define GL_ARRAY_BUFFER                   0x8892
#define GL_STATIC_DRAW                    0x88E4
#define GL_DYNAMIC_DRAW                   0x88E8
#define GL_FRAGMENT_SHADER                0x8B30
#define GL_VERTEX_SHADER                  0x8B31
#define GL_COMPILE_STATUS                 0x8B81
#define GL_LINK_STATUS                    0x8B82

#define GL_TEXTURE0                       0x84C0
#define GL_TEXTURE1                       0x84C1

typedef void WINAPI type_glGenVertexArrays(GLsizei n, GLuint *arrays);
typedef void WINAPI type_glGenBuffers(GLsizei n, GLuint *buffers);
typedef void WINAPI type_glBindVertexArray(GLuint array);
typedef void WINAPI type_glBindBuffer(GLenum target, GLuint buffer);
typedef void WINAPI type_glBufferData(GLenum target, GLsizeiptr size, const void *data, GLenum usage);
typedef void WINAPI type_glVertexAttribPointer(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void *pointer);
typedef void WINAPI type_glEnableVertexAttribArray(GLuint index);
typedef GLuint WINAPI type_glCreateShader(GLenum type);
typedef void WINAPI type_glShaderSource(GLuint shader, GLsizei count, GLchar **const_string, GLint *length);
typedef void WINAPI type_glCompileShader(GLuint shader);
typedef GLint WINAPI type_glGetUniformLocation(GLuint program, const GLchar *name);
typedef GLuint WINAPI type_glCreateProgram(void);
typedef void WINAPI type_glAttachShader(GLuint program, GLuint shader);
typedef void WINAPI type_glLinkProgram(GLuint program);
typedef void WINAPI type_glUseProgram(GLuint program);
typedef void WINAPI type_glUniform1i(GLint location, GLint v0);
typedef void WINAPI type_glDeleteShader(GLuint shader);
typedef void WINAPI type_glActiveTexture(GLenum texture);
typedef void WINAPI type_glGetProgramiv(GLuint program, GLenum pname, GLint *params);
typedef void WINAPI type_glGetShaderInfoLog(GLuint shader, GLsizei maxLength, GLsizei *length, GLchar *infoLog);
typedef void WINAPI type_glGetShaderiv(GLuint shader, GLenum pname, GLint *params);


typedef void WINAPI gl_uniform_matrix_4fv(GLint location, GLsizei count, GLboolean transpose, const GLfloat *value);

static type_glGenVertexArrays *glGenVertexArrays;
static type_glGenBuffers *glGenBuffers;
static type_glBindVertexArray *glBindVertexArray;
static type_glBindBuffer *glBindBuffer;
static type_glBufferData *glBufferData;
static type_glVertexAttribPointer *glVertexAttribPointer;
static type_glEnableVertexAttribArray *glEnableVertexAttribArray;
static type_glCreateShader *glCreateShader;
static type_glShaderSource *glShaderSource;
static type_glCompileShader *glCompileShader;
static type_glGetUniformLocation *glGetUniformLocation;
static type_glCreateProgram *glCreateProgram;
static type_glAttachShader *glAttachShader;
static type_glLinkProgram *glLinkProgram;
static type_glUseProgram *glUseProgram;
static type_glUniform1i *glUniform1i;
static type_glDeleteShader *glDeleteShader;
static type_glActiveTexture *glActiveTexture;
static type_glGetProgramiv *glGetProgramiv;
static type_glGetShaderInfoLog *glGetShaderInfoLog;
static type_glGetShaderiv *glGetShaderiv;

static void ResizePlatformBitBuffer(PlatformBitBuffer *p, int screenWidth, int screenHeight)
{
	p->width = screenWidth;
	p->height = screenHeight;
	p->stride = screenWidth * sizeof(i32);
	
	if (p->info != 0)
	{
		VirtualFree(p->info, 0, MEM_RELEASE);
	}
	int mem_size = screenWidth * screenHeight * sizeof(int) + sizeof(BITMAPINFO);
	p->info = VirtualAlloc(0, mem_size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	p->bits = (char*)p->info + sizeof(BITMAPINFO);
	
	BITMAPINFO *info = (BITMAPINFO*)(p->info);
	info->bmiHeader.biSize = sizeof(info->bmiHeader);
	info->bmiHeader.biWidth = screenWidth;
	info->bmiHeader.biHeight = screenHeight;
	info->bmiHeader.biPlanes = 1;
	info->bmiHeader.biBitCount = 8 * sizeof(i32);
	info->bmiHeader.biCompression = BI_RGB;
}

static void InitTexture_OpenGL(SimpleImage *img, i32 index)
{
	glBindTexture(GL_TEXTURE_2D, index);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, img->width, img->height, 0, GL_BGRA_EXT, GL_UNSIGNED_BYTE, img->pixels);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_BLEND);
}

static i32 PlatformUpdateDisplay(HDC hdc, SharedState *state, i32 screenWidth, i32 screenHeight)
{
	PlatformBitBuffer *bitBuff = &state->bitBuff;
	
#if 0
	i32 res = StretchDIBits(
	  hdc,
	  0,
	  0,
	  screenWidth,
	  screenHeight,
	  0,
	  0,
	  bitBuff->width,
	  bitBuff->height,
	  bitBuff->bits,
	  (BITMAPINFO*)(bitBuff->info),
	  DIB_RGB_COLORS,
	  SRCCOPY
	);
#elif 1
	// glViewport(0, 0, screenWidth, screenHeight);
	
	// glBindTexture(GL_TEXTURE_2D, 1);
	
	// glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, bitBuff->width, bitBuff->height, 0, GL_BGRA_EXT, GL_UNSIGNED_BYTE, bitBuff->bits);
	
	// glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	// glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	// glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
	// glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
	
	// glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
	
	// glEnable(GL_TEXTURE_2D);

	// glClearColor(1.0f, 1.0f, 0.0f, 1.0f);
	// glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	
	// glMatrixMode(GL_MODELVIEW);
	// glLoadIdentity();
	
	// glMatrixMode(GL_PROJECTION);
	// glLoadIdentity();
	
	// glBegin(GL_TRIANGLES);
	
	// glColor3f(1.0f, 1.0f, 1.0f);
	// glTexCoord2f(0.0f, 0.0f);
	// glVertex2i(-1, -1);
	// glTexCoord2f(1.0f, 0.0f);
	// glVertex2i(1, -1);
	// glTexCoord2f(1.0f, 1.0f);
	// glVertex2i(1, 1);
	
	// glTexCoord2f(0.0f, 0.0f);
	// glVertex2i(-1, -1);
	// glTexCoord2f(1.0f, 1.0f);
	// glVertex2i(1, 1);
	// glTexCoord2f(0.0f, 1.0f);
	// glVertex2i(-1, 1);
	
	// glEnd();
	
	// glDisable(GL_TEXTURE_2D);

    static_var b32 first_time = true;
    static_var GLuint program_id;
    static_var GLuint tex;
    static_var u32 vao;
    if (first_time)
    {
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8,
                     bitBuff->width, bitBuff->height, 0,
                     GL_BGRA, GL_UNSIGNED_BYTE, bitBuff->bits);

        f32 vertices[] = {
            // x     y     u     v
            -1.f, -1.f,  0.f, 0.f,
             1.f, -1.f,  1.f, 0.f,
             1.f,  1.f,  1.f, 1.f,

            -1.f, -1.f,  0.f, 0.f,
             1.f,  1.f,  1.f, 1.f,
            -1.f,  1.f,  0.f, 1.f
        };
        u32 VBO;
        
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &VBO);

        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE,
                              4 * sizeof(float), (void*)(2 * sizeof(float)));

        glBindVertexArray(0);

        GLchar *vertexShaderSource = ""
        "#version 330 core\n"
        "layout(location = 0) in vec2 aPos;\n"
        "layout(location = 1) in vec2 aUV;\n"
        "out vec2 vUV;\n"
        "\n"
        "void main() {\n"
        "    vUV = aUV;\n"
        "    gl_Position = vec4(aPos, 0.0, 1.0);\n"
        "}\n"
        "";
        GLuint vertex_shader_id = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertex_shader_id, 1, &vertexShaderSource, 0);
        glCompileShader(vertex_shader_id);

        GLchar *fragmentShaderSource = ""
        "#version 330 core\n"
        "in vec2 vUV;\n"
        "out vec4 FragColor;\n"
        "uniform sampler2D uTex;\n"
        "\n"
        "void main() {\n"
        "    FragColor = texture(uTex, vUV);\n"
        "}\n"
        "";
        GLuint fragment_shader_id = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragment_shader_id, 1, &fragmentShaderSource, NULL);
        glCompileShader(fragment_shader_id);

        program_id = glCreateProgram();

        glAttachShader(program_id, vertex_shader_id);
        glAttachShader(program_id, fragment_shader_id);
        glLinkProgram(program_id);

        glUseProgram(program_id);
        glUniform1i(glGetUniformLocation(program_id, "uTex"), 0);

        glDeleteShader(vertex_shader_id);
        glDeleteShader(fragment_shader_id);

        GLint linked;
        GLint compiled_vertex_shader;
        GLint compiled_fragment_shader;
        glGetProgramiv(program_id, GL_LINK_STATUS, &linked);
        glGetShaderiv(vertex_shader_id, GL_COMPILE_STATUS, &compiled_vertex_shader);
        glGetShaderiv(fragment_shader_id, GL_COMPILE_STATUS, &compiled_fragment_shader);

        if (!(linked && compiled_vertex_shader && compiled_fragment_shader))
        {
            char vertex_errors[4096];
            char fragment_errors[4096];
            char program_errors[4096];

            GLsizei ignored;
            glGetShaderInfoLog(vertex_shader_id, sizeof(vertex_errors), &ignored, vertex_errors);
            glGetShaderInfoLog(fragment_shader_id, sizeof(fragment_errors), &ignored, fragment_errors);
            glGetShaderInfoLog(program_id, sizeof(program_errors), &ignored, program_errors);
            
            INVALID_CODE_PATH;
        }

        first_time = false;
    }
    

    glViewport(0, 0, screenWidth, screenHeight);
    glClearColor(1.f, 1.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(program_id);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0,
                bitBuff->width, bitBuff->height,
                GL_BGRA, GL_UNSIGNED_BYTE, bitBuff->bits);

    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    
	SwapBuffers(hdc);
#endif
	
	return 0;
}

static void Win32GoBorderlessFullscreen(HWND hwnd)
{
	i32 w = GetSystemMetrics(SM_CXSCREEN);
	i32 h = GetSystemMetrics(SM_CYSCREEN);
	SetWindowLongPtr(hwnd, GWL_STYLE, WS_VISIBLE | WS_POPUP);
	SetWindowPos(hwnd, HWND_TOP, 0, 0, w, h, SWP_FRAMECHANGED);
}
static void Win32GoWindowed(HWND hwnd)
{
	SetWindowLongPtr(hwnd, GWL_STYLE, WS_VISIBLE | WS_OVERLAPPEDWINDOW);
	SetWindowPos(hwnd, HWND_TOP, 100, 100, 500, 500, SWP_FRAMECHANGED);
}
static i32 Win32GoFullscreen(HWND hwnd)
{
	// TODO: figure out how to implement fullscreen mode
	// TODO: read this https://devblogs.microsoft.com/oldnewthing/20100412-00/?p=14353
	/*DEVMODE dev{};
	dev.dmBitsPerPel = 32;
	dmPelsWidth = 1;
	dmPelsHeight = 1;
	dmDisplayFlags = DM_BITSPERPEL;
	ChangeDisplaySettings(0, CDS_FULLSCREEN);*/
	return 1;
}

static void ToggleFullscreen(HWND hwnd, SharedState *shared_state)
{
    if (shared_state->screen_mode == SCREEN_MODE_WINDOWED)
    {
        Win32GoBorderlessFullscreen(hwnd);
        shared_state->screen_mode = SCREEN_MODE_BORDERLESS_FULLSCREEN;
    }
    else
    {
        Win32GoWindowed(hwnd);
        shared_state->screen_mode = SCREEN_MODE_WINDOWED;
    }
}

static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	LRESULT res = 0;
	SharedState *shared_state = (SharedState*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
	
    switch (uMsg)
    {
        case WM_DESTROY:
        {
            PostQuitMessage(0);
        } break;

        case WM_CLOSE:
        {
            global_running = false;
        } break;

        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
        case WM_MOUSEMOVE:
        {
            i32 x = GET_X_LPARAM(lParam);
            i32 y = GET_Y_LPARAM(lParam);

            b32 was_down = (lParam & (1 << 30)) != 0;
            b32 is_down  = (lParam & (1 << 31)) == 0;

            if (shared_state)
            {
                // NOTE: Windows gives us coordinates where Y goes down from top-left corner,
                // here we invert it because up Y seems more intuitive. 
                shared_state->input.mouse_x = x;
                shared_state->input.mouse_y = shared_state->bitBuff.height-y;

                if (wParam == MK_LBUTTON)
                {
                    shared_state->input.keys[INPUT_MOUSE1] <<= 1;
                    shared_state->input.keys[INPUT_MOUSE1] += (u8)is_down;
                }
                else
                {
                    shared_state->input.keys[INPUT_MOUSE1] <<= 1;
                    //shared_state->is_lmb_down = 0;
                }
            }
        } break;

        case WM_KEYUP:
        case WM_KEYDOWN:
        case WM_SYSKEYUP:
        case WM_SYSKEYDOWN:
        {
            WORD vkCode = LOWORD(wParam);
            WORD keyFlags = HIWORD(lParam);

            WORD scanCode = LOBYTE(keyFlags);
            BOOL isExtendedKey = (keyFlags & KF_EXTENDED) == KF_EXTENDED;

            if (isExtendedKey)
            {
                scanCode = MAKEWORD(scanCode, 0xE0);
            }

            b32 was_down = (lParam & (1 << 30)) != 0;
            b32 is_down  = (lParam & (1 << 31)) == 0;

            if (shared_state != 0)
            {
                if (is_down)
                {
                    b32 is_alt_down = lParam & (1 << 29);
                    if ((wParam == VK_F4) && is_alt_down)
                    {
                        global_running = false;
                    }
                    if ((wParam == VK_RETURN) && is_alt_down)
                    {
                        ToggleFullscreen(hwnd, shared_state);
                    }
                }
                switch (vkCode)
                {
                    case VK_SHIFT:   // converts to VK_LSHIFT or VK_RSHIFT
                    case VK_CONTROL: // converts to VK_LCONTROL or VK_RCONTROL
                    case VK_MENU:    // converts to VK_LMENU or VK_RMENU
                        vkCode = LOWORD(MapVirtualKeyW(scanCode, MAPVK_VSC_TO_VK_EX));
                    default:
                    {
                        shared_state->input.keys[vkCode] <<= 1;
                        shared_state->input.keys[vkCode] += (u8)is_down;
                    } break;
                }
            }
        } break;

        case WM_SIZE:
        {
            UINT width = LOWORD(lParam);
            UINT height = HIWORD(lParam);
            
            if (shared_state)
            {
                PlatformBitBuffer *bitBuff = &shared_state->bitBuff;
                
                ResizePlatformBitBuffer(bitBuff, width, height);
                // TODO: do we need to do something on resize?
                // Does the game freeze if we resize? Find out!
                // For now we update display to show black screen
                
                HDC hdc = GetDC(hwnd);
                PlatformUpdateDisplay(hdc, shared_state, width, height);
                ReleaseDC(hwnd, hdc);
            }
        } break;

        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            RECT clientRect = {};
            GetClientRect(hwnd, &clientRect);

            UINT width = clientRect.right - clientRect.left;
            UINT height = clientRect.bottom - clientRect.top;

            if (shared_state)
            {
                PlatformBitBuffer *bitBuff = &shared_state->bitBuff;
                ResizePlatformBitBuffer(bitBuff, width, height);
                // TODO: same as TODO above - do we need to do something special here?
                PlatformUpdateDisplay(hdc, shared_state, width, height);
                EndPaint(hwnd, &ps);
            }
        } break;

	    default:
		{
			// TODO: there is an issue with windows' moving and sizing 'modal mode'
			// which causes the app to freeze while user holds LMB on one of the window borders
			// https://stackoverflow.com/questions/3102074/win32-my-application-freezes-while-the-user-resizes-the-window
			res = DefWindowProc(hwnd, uMsg, wParam, lParam);
		} break;
    }
	
	return res;
}

static void ProcessCommandBuffer_OpenGL(PlatformBitBuffer *bitBuff, CommandBuffer *cmdBuff)
{
    glViewport(0, 0, bitBuff->width, bitBuff->height);
    
    //glEnable(GL_DEPTH_TEST);
    
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
       
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    
    glMatrixMode(GL_PROJECTION);
    
    f32 proj_mat[] = 
    {
         2,  0,  0,             0,
         0,  2,  0,             0,
         0,  0,  1.0f/1000.0f,  0,
        -1, -1,  -1,            1
    };
    glLoadMatrixf(proj_mat);
    
    for (u32 offset = 0; offset < cmdBuff->used;)
    {
        CommandHeader *header = (CommandHeader*)(cmdBuff->base_memory + offset);
        offset += sizeof(*header);
        
        switch (header->command_type)
        {
            case COMMAND_TYPE_CLEAR:
            {
                Command_Clear *cmd = (Command_Clear*)(cmdBuff->base_memory + offset);
                glClearColor(cmd->color.r, cmd->color.g, cmd->color.b, cmd->color.a);
                glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
                offset += sizeof(*cmd);
            } break;

            case COMMAND_TYPE_SET_TRANSFORM:
            {
                Command_SetTransform *cmd = (Command_SetTransform*)(cmdBuff->base_memory + offset);
                glMatrixMode(GL_MODELVIEW);
                glLoadMatrixf((const GLfloat*)cmd->transform.elem);
                offset += sizeof(*cmd);
            } break;
            
            case COMMAND_TYPE_SET_VERTICES:
            {
                Command_SetVertices *cmd = (Command_SetVertices*)(cmdBuff->base_memory + offset);
                // DO NOTHING (for now)
                offset += sizeof(*cmd);
            } break;

            case COMMAND_TYPE_RECTANGLE:
    		{
                Command_Rectangle *cmd = (Command_Rectangle*)(cmdBuff->base_memory + offset);
                glColor4f(cmd->color.r, cmd->color.g, cmd->color.b, cmd->color.a);
                v2 x_axis = cmd->x_axis;
                v2 y_axis = cmd->y_axis;
    			glBegin(GL_QUADS);
                    glVertex3f(cmd->origin.x, cmd->origin.y, 0);
                    glVertex3f(cmd->origin.x+x_axis.x, cmd->origin.y+x_axis.y, 0);
                    glVertex3f(cmd->origin.x+x_axis.x+y_axis.x, cmd->origin.y+x_axis.y+y_axis.y, 0);
                    glVertex3f(cmd->origin.x+y_axis.x, cmd->origin.y+y_axis.y, 0);
                glEnd();
    			offset += sizeof(*cmd);
    		} break;
            
            case COMMAND_TYPE_TRIANGLE:
            {
                Command_Triangle *cmd = (Command_Triangle*)(cmdBuff->base_memory + offset);
                
                glEnable(GL_TEXTURE_2D);
                glBindTexture(GL_TEXTURE_2D, 2);
                if (cmd->tex->index == 0)
                {
                	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, cmd->tex->width, cmd->tex->height, 0, GL_BGRA_EXT, GL_UNSIGNED_BYTE, cmd->tex->pixels);

                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                    //glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                    //glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
                    
                    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
                    
                    cmd->tex->index = 2;
                }
                glBegin(GL_TRIANGLES);
    
                glColor4f(cmd->color.r, cmd->color.g, cmd->color.b, cmd->color.a);
                
                for (i32 i = 0; i < 3; i++)
                {
                    glTexCoord4f(cmd->tex_points[i].u/cmd->points[i].z, (1.0f-cmd->tex_points[i].v)/cmd->points[i].z, 0.0f, 1.0f/cmd->points[i].z);
    			    //glTexCoord2f(cmd->tex_points[i].u, cmd->tex_points[i].v);
    			    glVertex3f(cmd->points[i].x, cmd->points[i].y, cmd->points[i].z);
    			}
    			
    			glEnd();
    			//auto err = glGetError();
    			//ASSERT(0);
    			glDisable(GL_TEXTURE_2D);
    			
    			offset += sizeof(*cmd);
    		} break;
    		/*
    		case COMMAND_TYPE_INIT_TEXTURE:
    		{
    			Command_InitTexture *cmd = (Command_InitTexture*)(cmdBuff->base_memory + offset);
    			InitTexture_OpenGL();
    			offset += sizeof(*cmd);
    		} break;*/
    		
    		default: INVALID_CODE_PATH; break;
    	}
    }
}

typedef struct PlatformWorkQueueEntry PlatformWorkQueueEntry;
struct PlatformWorkQueueEntry
{
    platform_work_queue_callback *callback;
    void *data;
};

struct PlatformWorkQueue
{
    u32 volatile next_entry_to_read;
    u32 volatile next_entry_to_write;
    
    u32 volatile completion_goal;
    u32 volatile completion_count;
    
    PlatformWorkQueueEntry entries[256];
    
    HANDLE semaphore_handle;
};

typedef struct W32ThreadInfo W32ThreadInfo;
struct W32ThreadInfo
{
    PlatformWorkQueue *queue;
};

static void W32AddWorkEntry(PlatformWorkQueue *queue, platform_work_queue_callback *callback, void *data)
{
    u32 next_entry_to_write = queue->next_entry_to_write;
    u32 new_next_entry_to_write = (next_entry_to_write + 1) % ARRAY_LENGTH(queue->entries);
    ASSERT(new_next_entry_to_write != queue->next_entry_to_read);
    PlatformWorkQueueEntry *entry = queue->entries + next_entry_to_write;
    entry->callback = callback;
    entry->data = data;
    queue->completion_goal++;
    
    _mm_sfence();
    
    queue->next_entry_to_write = new_next_entry_to_write;
    ReleaseSemaphore(queue->semaphore_handle, 1, 0);
}

static b32 W32ProcessNextEntry(PlatformWorkQueue *queue)
{
    b32 has_processed = false;
    u32 next_entry_to_read = queue->next_entry_to_read;
    u32 new_next_entry_to_read = (next_entry_to_read + 1) % ARRAY_LENGTH(queue->entries);
    
    if (next_entry_to_read != queue->next_entry_to_write)
    {
        u32 index = InterlockedCompareExchange((LONG volatile*)&queue->next_entry_to_read,
                                                new_next_entry_to_read,
                                                next_entry_to_read);
        if (index == next_entry_to_read)
        {
            has_processed = true;
            PlatformWorkQueueEntry *entry = queue->entries + index;
            entry->callback(queue, entry->data);
            InterlockedIncrement((LONG*)&queue->completion_count);
        }
    }
    
    return has_processed;
}

static void W32CompleteAllWork(PlatformWorkQueue *queue)
{
    while (queue->completion_count != queue->completion_goal)
    {
    	W32ProcessNextEntry(queue);
    }
    
    queue->completion_count = 0;
    queue->completion_goal = 0;
}

static void WorkExample(PlatformWorkQueue *queue, void *data)
{
    char buffer[256];
    wsprintfA(buffer, "thread #%d: %s\n", GetCurrentThreadId(), (char*)data);
    OutputDebugStringA(buffer);
}

static void PushString(PlatformWorkQueue *queue, char *str)
{
    W32AddWorkEntry(queue, WorkExample, str);
}

DWORD ThreadProc(LPVOID lpParameter)
{
    W32ThreadInfo *threadInfo = (W32ThreadInfo *)lpParameter;
    
    for (;;)
    {
        if (!W32ProcessNextEntry(threadInfo->queue))
        {
            WaitForSingleObjectEx(threadInfo->queue->semaphore_handle, INFINITE, FALSE);
       	}
    }
}

typedef struct
{
    PlatformBitBuffer *bitBuff;
    f32 *depth_buffer; // TODO: probably not thread safe to pass this to all threads? Investigate
    Command_Triangle *cmd;
    i32 x_min;
    i32 y_min;
    i32 x_max;
    i32 y_max;
} TriangleRenderWork;

static PLATFORM_WORK_QUEUE_CALLBACK(DoTriangleRenderWork)
{
    TriangleRenderWork *work = (TriangleRenderWork*)data;
    Command_Triangle *cmd = (Command_Triangle*)(work->cmd);
    newTextureTriangle(work->bitBuff, cmd->points[0], cmd->points[1], cmd->points[2],
                                cmd->tex_points[0], cmd->tex_points[1], cmd->tex_points[2],
                                cmd->tex, work->depth_buffer, cmd->color,
                                work->x_min, work->y_min, work->x_max, work->y_max);
}


