/*
project.h - snake game project
2023-07-30, onion
*/


typedef struct profiler_snapshot_storage profiler_snapshot_storage;
struct profiler_snapshot_storage
{
    u8 memory[KILOBYTES(500)];

    u32 max_snapshot_size;
    u32 max_capacity;
    u32 count;
    u32 last_index;
    u32 active_index;
};

typedef struct project_snake project_snake;
struct project_snake
{
    SnakeGameState game_state;
    MemoryArena arena;
    f32 time_since_last_update;
    SimpleImage apple_texture;

    font_info font;

    profiler_snapshot_storage profile_storage;
    b32 stop_collecting_snapshots;
    b32 display_debug_ui;

    MemoryArena *ui_build_arenas[2];
};

static i32 ExpectedI32(u8 **at)
{
    i32 result = *(i32*)(*at);
    *at += sizeof(i32);
    return result;
}

static void LoadFont(font_info *font, MemoryArena *arena, string filename)
{
    string file_contents = PlatformApi.ReadEntireAssetFile(arena, filename);
    if (file_contents.count)
    {
        u8 *at = file_contents.data;

        font->ascent = ExpectedI32(&at);
        font->descent = ExpectedI32(&at);
        font->line_gap = ExpectedI32(&at);
        
        u32 glyph_count = (u32)ExpectedI32(&at);
        glyph_count++;
        font->glyph_count = glyph_count;

        font->glyphs = ArenaPushArray(arena, glyph_count, SimpleImage);

        font->glyphs[0] = global_nil_image;

        for (u32 image_index = 1; image_index < glyph_count; image_index++)
        {
            SimpleImage *glyph = font->glyphs + image_index;

            glyph->width = ExpectedI32(&at);
            glyph->height = ExpectedI32(&at);
            glyph->xoff = ExpectedI32(&at);
            glyph->yoff = ExpectedI32(&at);
            glyph->advance = ExpectedI32(&at);

            glyph->stride = glyph->width*sizeof(i32);

            glyph->kern_table_length = ExpectedI32(&at);

            glyph->kern_table = (kern_info *)at;
            at += sizeof(kern_info)*glyph->kern_table_length;

            glyph->pixels = (i32*)at;
            at += sizeof(i32)*glyph->width*glyph->height;
        }

        font->codepoint_map = (u32*)at;
    }
}

static SimpleImage LoadAssetTexture(MemoryArena *arena, string filename)
{
    string file_contents = PlatformApi.ReadEntireAssetFile(arena, filename);

    SimpleImage result = ParseImage(arena, file_contents, filename);

    return result;
}


static void SaveProfileSnapshot(profiler_snapshot_storage *storage, profiling_result *timings)
{
    u32 times_size = sizeof(*timings->times)*timings->measure_count;
    u32 snapshot_size = sizeof(*timings) + times_size;
    if (snapshot_size > storage->max_snapshot_size)
    {
        // NOTE: The way we store our snapshots is that we divide given memory into
        // fixed sized blocks (since snapshots are going to be mostly of the same size)
        // and store measurements like in a circular buffer.
        // If we ever encounter a snapshot bigger than we expected, just reset and record
        // new snapshots from scratch with the new max snapshot size, no big deal.

        // NOTE: We also reserve the first slot for a nil object.
        storage->max_snapshot_size = snapshot_size;
        storage->max_capacity = sizeof(storage->memory) / storage->max_snapshot_size;
        ASSERT(storage->max_capacity >= 2);
        
        storage->count = 0;
        storage->last_index = 0;
        storage->active_index = 0;

        ZeroMemorySize(sizeof(*timings), storage->memory);
    }

    if (storage->count < storage->max_capacity)
    {
        storage->count++;
    }
    storage->last_index++;
    if (storage->last_index >= storage->max_capacity)
    {
        storage->last_index = 1;
    }
    storage->active_index = storage->last_index;
    
    u32 offset = storage->last_index * storage->max_snapshot_size;
    profiling_result copy = *timings;
    copy.times = (measured_time*)(storage->memory + offset + sizeof(copy));
    CopyMemorySize(sizeof(copy), &copy, storage->memory+offset);
    CopyMemorySize(times_size, timings->times, storage->memory+offset+sizeof(copy));
}

static profiling_result* GetActiveSnapshot(profiler_snapshot_storage *storage)
{
    u32 offset = storage->active_index * storage->max_snapshot_size;
    profiling_result *result = (profiling_result *)(storage->memory + offset);
    return result;
}

static void SetPreviousSnapshotActive(profiler_snapshot_storage *storage)
{
    u32 index = storage->active_index - 1;
    if (index == 0)
    {
        index = storage->count;
    }

    // NOTE: not allowing wrapping back to the last recorded snapshot
    if (storage->last_index != index)
    {
        storage->active_index = index;
    }
}


static void DrawDebugInfo(SharedState *shared_state, project_snake *state, f32 delta_time)
{
    CommandBuffer *cmdBuff = &shared_state->cmdBuff;

    u32 width = shared_state->bitBuff.width;
    u32 height = shared_state->bitBuff.height;

    UI_padding root_padding = {20, 20, 20, 20};
    UI_Begin(&shared_state->input, &shared_state->cmdBuff, &state->font, width, height, root_padding, 20);

    i32 ms = (i32)(delta_time * 1000.0f);
    UI_Width(UI_px(270)) UI_Height(UI_px(30))
        UI_Textf(V4(1, 1, 1, 1), "frame time: %dms###frame timer", ms);


    UI_widget *bar;
    UI_Width(UI_px(500)) UI_Height(UI_px(50)) UI_Padding(2, 0, 2, 0)
    {
        bar = WidgetFromCString(UI_draw_background, V4(0.925f, 0.325f, 0.325f, 1.0f), "bar");
    }

    UI_Parent(bar) UI_Direction(UI_LEFT_TO_RIGHT)
    {
        v4 color_list[7];
        color_list[0] = V4(1, 0, 0, 1.0f);
        color_list[1] = V4(0, 1, 0, 1.0f);
        color_list[2] = V4(0, 0, 1, 1.0f);
        color_list[3] = V4(0.325f, 0.925f, 0.325f, 1.0f);
        color_list[4] = V4(0.325f, 0.325f, 0.925f, 1.0f);
        color_list[5] = V4(0.925f, 0.325f, 0.925f, 1.0f);
        color_list[6] = V4(0.325f, 0.925f, 0.925f, 1.0f);

        u64 cycle_budget = shared_state->cycle_budget;
        profiling_result *timings = shared_state->profiling_timings;
        if (timings && cycle_budget)
        {
            if (!state->stop_collecting_snapshots)
            {
                SaveProfileSnapshot(&state->profile_storage, timings);
            }

            profiling_result *active_timings = GetActiveSnapshot(&state->profile_storage);

            f32 ratio = (f32)((f64)active_timings->total_cycle_count/(f64)cycle_budget);

            //v2 start = min;
            //UI_widget *whitebar;
            //UI_Width(UI_RelativeSize(ratio)) UI_Height(UI_RelativeSize(1.0f))
            //{
            //    whitebar = WidgetFromCString(UI_draw_background, V4(1, 1, 1, 1), "whitebar");
            //}

            //UI_Parent(whitebar)
            for (u32 i = 0; i < active_timings->measure_count; i++)
            {
                measured_time *time = active_timings->times + i;
                f32 r = (f32)((f64)time->elapsed_cycles/(f64)cycle_budget);
                f32 portion_of_frame_time = (f32)((f64)time->elapsed_cycles/(f64)active_timings->total_cycle_count);

                UI_Width(UI_RelativeSize(r))
                    UI_Height(UI_RelativeSize(1.0f))
                    UI_Tooltipf("%s (%llu cycles, %f%%)", time->label, time->elapsed_cycles, portion_of_frame_time * 100.f)
                    UI_Boxf(color_list[i%(ARRAY_LENGTH(color_list))], "box%d", i);
            }
        }
    }

    u32 total = state->profile_storage.count;
    u32 active_snapshot = (state->profile_storage.count - (state->profile_storage.last_index - state->profile_storage.active_index - (state->profile_storage.last_index < state->profile_storage.active_index ? 1 : 0))) % (state->profile_storage.count+1);
    UI_Width(UI_px(270)) UI_Height(UI_px(20))
        UI_Textf(V4(1, 1, 1, 1), "%d / %d###snapshot index display", active_snapshot, total);

    // UI_Width(UI_px(270)) UI_Height(UI_px(50))
    //     UI_Textf(V4(1, 1, 1, 1), "%d / %d###xd", state->profile_storage.last_index, state->profile_storage.active_index);
    
    UI_Width(UI_px(30)) UI_Height(UI_px(20))
    if (UI_Pressed(UI_Button(V4(.75f, .75f, .75f, 1), "<")))
    {
        state->stop_collecting_snapshots = true;
        SetPreviousSnapshotActive(&state->profile_storage);
    }
    
    UI_End();
}

static UPDATE_PROJECT_FUNCTION(UpdateProjectSnakeGame)
{
    project_snake *p_state = (project_snake *)(state->project_memory);
    SnakeGameState *game_state = &p_state->game_state;
    MemoryArena *arena = &p_state->arena;
    f32 delta_time = state->delta_time;
    
    if (!state->project_memory_is_init)
    {
        arena->base = (u8 *)(state->project_memory) + sizeof(*p_state);
        arena->size = state->project_memory_size - sizeof(*p_state);
        UpdateSnakeGameState(arena, game_state);

        p_state->apple_texture = LoadAssetTexture(arena, STRING("apple.bmp"));
        LoadFont(&p_state->font, arena, STRING("pack1.asset"));

        p_state->ui_build_arenas[0] = SubArena(arena, KILOBYTES(16));
        p_state->ui_build_arenas[1] = SubArena(arena, KILOBYTES(16));

        global_ui_state.arena = arena;
        global_ui_state.build_arena[0] = p_state->ui_build_arenas[0];
        global_ui_state.build_arena[1] = p_state->ui_build_arenas[1];

        p_state->display_debug_ui = true;
        
        state->project_memory_is_init = true;
    }

    if (state->hot_reloaded)
    {
        // NOTE: refreshes global values.
        // TODO: is there a better way to handle persistent global variables on dll reload?
        global_ui_state.arena = arena;
        global_ui_state.build_arena[0] = p_state->ui_build_arenas[0];
        global_ui_state.build_arena[1] = p_state->ui_build_arenas[1];
    }

    if (KeyWasPressed(&state->input, INPUT_F3))
    {
        //p_state->stop_collecting_snapshots = 1 - p_state->stop_collecting_snapshots;
        p_state->display_debug_ui = 1 - p_state->display_debug_ui;
    }
    
    if (KeyIsDown(&state->input, INPUT_LEFT) || KeyIsDown(&state->input, 'A'))
    {
        if (game_state->snake_direction.x != 1)
        {
            game_state->snake_direction.x = -1;
            game_state->snake_direction.y = 0;
        }
    }
    else if (KeyIsDown(&state->input, INPUT_RIGHT) || KeyIsDown(&state->input, 'D'))
    {
        if (game_state->snake_direction.x != -1)
        {
            game_state->snake_direction.x = 1;
            game_state->snake_direction.y = 0;
        }
    }
    else if (KeyIsDown(&state->input, INPUT_UP) || KeyIsDown(&state->input, 'W'))
    {
        if (game_state->snake_direction.y != -1)
        {
            game_state->snake_direction.x = 0;
            game_state->snake_direction.y = 1;
        }
    }
    else if (KeyIsDown(&state->input, INPUT_DOWN) || KeyIsDown(&state->input, 'S'))
    {
        if (game_state->snake_direction.y != 1)
        {
            game_state->snake_direction.x = 0;
            game_state->snake_direction.y = -1;
        }
    }
       
    p_state->time_since_last_update += delta_time;
    f32 update_interval = 0.2f;
    if (p_state->time_since_last_update >= update_interval)
    {
        p_state->time_since_last_update -= update_interval;
        UpdateSnakeGameState(arena, game_state);
    }

    v2 visible_min = V2(-0.5, -0.5);
    v2 visible_max = V2(10.5, 10.5);
    SetOrthographicCamera(&state->cmdBuff, visible_min, visible_max);
    ClearCommand(&state->cmdBuff, V4(0.05f, 0.05f, 0.05f, 1.0f));
    for (u32 i = 0; i < game_state->field_height; i++)
    {
        for (u32 j = 0; j < game_state->field_width; j++)
        {
            if (((i+j) & 1) == 1)
            {
                continue;
            }
            v2 min = V2((f32)j, (f32)i);
            v2 max = V2((f32)(j+1), (f32)(i+1));
            v4 color = V4(0.125f, 0.125f, 0.125f, 1.0f);
            RectangleCommand(&state->cmdBuff, color, Rect2MinMax(min, max), 0);
        }
    }
    
    // render snake
    u32 segment_index = game_state->snake_start;
    b32 odd = false;
    for (u32 i = 0; i < game_state->snake_length; i++)
    {
        v2i p = game_state->snake_segments[segment_index];
        v2 min = V2((f32)p.x, (f32)p.y);
        v2 max = V2((f32)(p.x+1), (f32)p.y+1);
        v4 color = odd ? V4(0.125f, 0.825f, 0.125f, 1.0f) : V4(0.125f, 0.725f, 0.125f, 1.0f);
        RectangleCommand(&state->cmdBuff, color, Rect2MinMax(min, max), 0);
        odd = 1 - odd;
        segment_index = (segment_index-1) % MAX_SNAKE_LENGTH;
    }
    // render food
    v2i p = game_state->fruit_pos;
    v2 min = V2((f32)p.x, (f32)p.y);
    v2 max = V2(min.x+1, min.y+1);
    v4 color = V4(0.825f, 0.125f, 0.125f, 1.0f);
    RectangleCommand(&state->cmdBuff, color, Rect2MinMax(min, max), &p_state->apple_texture);

    if (p_state->display_debug_ui)
    {
        SetOrthographicCamera(&state->cmdBuff, V2(0, 0), V2((f32)state->bitBuff.width, (f32)state->bitBuff.height));
        DrawDebugInfo(state, p_state, state->delta_time);
    }
    
    // Sound
    // for (i32 i = 0; i < state->soundBuff.samples_to_fill; i++)
    // {
    // 	i16 value = 0;
    // 	((i16 *)(state->soundBuff.buffer))[2*i] = value;
    // 	((i16 *)(state->soundBuff.buffer))[2*i+1] = value;
    // }
}

