/*
ttt.c - declaration of the function that gets called by the platform layer every
frame. This is also a convinient place to switch out the update function
for a different one of some other project.

2023-09-29, onion
*/

#include "../base/base.h"

#define STB_SPRINTF_IMPLEMENTATION
#define STB_SPRINTF_STATIC
// #include "../third_party/stb_sprintf.h"

#include <stdarg.h>
static b32 PrintCharIfAble(char *buf, int bytes_written, int count, char c)
{
    b32 char_written = false;
    if (bytes_written < count-1)
    {
        buf[bytes_written] = c;
        char_written = true;
    }
    return char_written;
}
// NOTE: returns new bytes_written value
static u32 PrintUnsignedInteger(char *buf, int bytes_written, int count, u64 integer, u32 number_of_digits)
{
    u64 divide_by = 1;
    for (u32 i = 0;
                i < number_of_digits-1;
                i++)
    {
        divide_by *= 10;
    }
    u64 mod_by = 10;
    b32 first_digit = true;
    for (u32 i = 0;
                i < number_of_digits;
                (i++, divide_by /= 10))
    {
        char digit = (char)((integer / divide_by) % mod_by);
        ASSERT(digit >= 0 && digit <= 9);
        digit += '0';
        b32 last_digit = (i == number_of_digits-1);
        if (first_digit && digit == '0' && !last_digit)
        {
            continue;
        }
        first_digit = false;

        b32 char_written = PrintCharIfAble(buf, bytes_written, count, digit);
        bytes_written += char_written;
        if (!char_written)
        {
            break;
        }
    }
    return bytes_written;
}

// NOTE: enables type checking for variadic functions (clang only)
#if COMPILER_CLANG
# define FORMAT_FUNCTION(fmt, va) __attribute__((format(printf, fmt ,va)))
#else
# define FORMAT_FUNCTION(fmt, va)
#endif
// NOTE: Always writes null-terminated strings to buffer.
// Returns number of written bytes, not including the null terminator
static int ttt_vsnprintf(char *buf, int count, const char *fmt, va_list va)
{
    ASSERT(count >= 1);
    int bytes_written = 0;
    
    for (const char *at = fmt; *at && bytes_written < count-1; at++)
    {
        if (0) {}
        else if (at[0] == '%' && at[1] == 'l' && at[2] == 'l' && at[3] == 'u')
        {
            at += 3;
            u64 arg = va_arg(va, u64);
            // NOTE: max u64 value is 18 446 744 073 709 551 615
            u32 number_of_digits = 20;
            bytes_written = PrintUnsignedInteger(buf, bytes_written, count, arg, number_of_digits);
        }
        else if (at[0] == '%' && at[1] == 'd')
        {
            at += 1;
            int arg = va_arg(va, int);
            // NOTE: int max value is 2 147 483 647, so 10 digits long.
            // TODO: add support for negative numbers
            u32 number_of_digits = 10;
            bytes_written = PrintUnsignedInteger(buf, bytes_written, count, (u64)arg, number_of_digits);
        }
        else if (at[0] == '%' && at[1] == 's')
        {
            at += 1;
            char *arg = va_arg(va, char*);

            if (arg)
            {
                while (*arg && bytes_written < count-1)
                {
                    buf[bytes_written++] = *arg;
                    arg++;
                }
            }
        }
        else if (at[0] == '%' && at[1] == '%')
        {
            at += 1;
            buf[bytes_written++] = '%';
        }
        else if (at[0] == '%' && at[1] == 'f')
        {
            at += 1;
            // NOTE: float is promoted to double when passed as an argument in a variadic
            f64 arg = va_arg(va, f64);

            // TODO: THIS IS A PLACEHOLDER, ACTUAL IMPLEMENTATION REQUIRED
            u64 left = (u64)(arg / 1.0);
            u64 right = (u64)((arg * 1000000.0) / 1.0f);

            bytes_written = PrintUnsignedInteger(buf, bytes_written, count, left, 10);
            bytes_written += PrintCharIfAble(buf, bytes_written, count, '.');
            bytes_written = PrintUnsignedInteger(buf, bytes_written, count, right, 2); // won't print leading zeroes
        }
        else
        {
            buf[bytes_written++] = *at;
        }
    }

//vsnprintf_end:
    ASSERT(bytes_written <= count-1);
    buf[bytes_written] = '\0';
    
    return bytes_written;
}

#if !defined(vsnprintf)
# if 0
#  define vsnprintf stbsp_vsnprintf
# else
#  define vsnprintf ttt_vsnprintf
# endif
#endif

#include "platform_interface.h"
#include "simple_math.h"
#include "simple_parser.h"
#include "simple_image.h"
#include "command_buffer.h"
#include "ui.h"
platform_api PlatformApi;

#include "snake_game.h"
#include "project.h"
#include "project_cube3d.h"
//#include "project_image_render.h"


UPDATE_PROJECT_FUNCTION(UpdateProject)
{
    PlatformApi = state->PlatformApi;
    
    UpdateProjectSnakeGame(state);
    //UpdateProjectImageRender(state);
    //UpdateProject3DCube(state);
    //UpdateProjectHamming(state);
}
