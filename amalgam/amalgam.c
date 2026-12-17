#include "../base/base.h"

#include <stdio.h>
#include <windows.h>

string ReadEntireFile(MemoryArena *arena, string dir, string filename)
{
    string contents = {};

    // TODO: check correctness of the file path? (no extra slashes)    
    string complete_path = Concat(arena, dir, filename);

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
            contents.count = bytes_read_total;

            ASSERT(size.QuadPart == bytes_read_total);

            CloseHandle(file);
        }
    }
    else
    {
        printf("%s\n", complete_path_cstr);
        INVALID_CODE_PATH;
    }

    ASSERT(contents.count != 0);

    return contents;
}

void WriteFile_(MemoryArena *arena, string work_dir, string main_file, FILE *output)
{
    string_node *node = SplitStringByLines(arena, main_file);
    while (node && node != &global_nil_string_node)
    {
        string line = node->str;

        string pattern = STRING("#include \"");
        if (StartsWith(line, pattern))
        {
            line.count--; // trim the "
            string filename = TrimLeft(line, pattern.count);
            string_find_result find = FindLastOccurrence(filename, '/');
            string dir = work_dir;
            if (find.found)
            {
                string_divide_result divide = DivideStringByOffset(filename, find.offset);
                dir = Concat(arena, dir, divide.left);
                // TODO: could clear used memory at the end of the function,
                // if we ever have memory problems
                filename = divide.right;
            }
            string sub_file = ReadEntireFile(arena, dir, filename);
            WriteFile_(arena, dir, sub_file, output);
        }
        else
        {
            fwrite(line.data, line.count, 1, output);
            fwrite("\n", 1, 1, output);
        }
        
        node = node->next;
    }
}

int main()
{
    u64 arena_size = MEGABYTES(500);
    void *arena_base = VirtualAlloc(0, arena_size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    MemoryArena arena = Arena(arena_size, arena_base);

    string work_dir = STRING("../src/");
    
    string main_file = ReadEntireFile(&arena, work_dir, STRING("win32_main_ttt.c"));
    FILE *output = fopen("amalgam_win32_main_ttt.c", "w");
    WriteFile_(&arena, work_dir, main_file, output);
    fclose(output);

    main_file = ReadEntireFile(&arena, work_dir, STRING("ttt.c"));
    output = fopen("amalgam_ttt.c", "w");
    WriteFile_(&arena, work_dir, main_file, output);
    fclose(output);
    
    return 0;
}
