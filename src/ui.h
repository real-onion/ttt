typedef enum UI_axis UI_axis;
enum UI_axis
{
    UI_x_axis,
    UI_y_axis,
    UI_AXIS_COUNT,
};

typedef enum UI_layout_direction UI_layout_direction;
enum UI_layout_direction
{
    UI_TOP_TO_BOTTOM,
    UI_LEFT_TO_RIGHT,
    UI_BOTTOM_TO_TOP,
    UI_RIGHT_TO_LEFT
};

typedef enum UI_widget_flags UI_widget_flags;
enum UI_widget_flags
{
    UI_clickable       = (1 << 0),
    UI_draw_text       = (1 << 1),
    UI_draw_background = (1 << 2),
};

typedef enum UI_size_kind UI_size_kind;
enum UI_size_kind
{
    UI_Size_Null,
    UI_Size_Pixels,
    UI_Size_Relative,
    UI_Size_ChildrenSum,
    UI_Size_TextContent,
};

typedef struct UI_size UI_size;
struct UI_size
{
    UI_size_kind kind;
    f32 value;
};

static UI_size UI_px(f32 size)
{
    UI_size result = {};
    result.kind = UI_Size_Pixels;
    result.value = size;
    return result;
}

static UI_size UI_RelativeSize(f32 size)
{
    UI_size result = {};
    result.kind = UI_Size_Relative;
    result.value = size;
    return result;
}

static UI_size UI_ChildrenSumSize()
{
    UI_size result = {};
    result.kind = UI_Size_ChildrenSum;
    return result;
}

static UI_size UI_InnerTextSize() //
{
    UI_size result = {};
    result.kind = UI_Size_TextContent;
    return result;
}

typedef struct UI_key UI_key;
struct UI_key
{
    u64 value;
};

typedef union UI_padding UI_padding;
union UI_padding
{
    struct
    {
        i32 top;
        i32 right;
        i32 bottom;
        i32 left;
    };
    i32 values[4];
};

typedef struct UI_widget UI_widget;
struct UI_widget
{
    UI_widget *first;
    UI_widget *last;
    UI_widget *next;
    UI_widget *prev;
    UI_widget *parent;

    UI_widget *hash_next;
    UI_widget *hash_prev;
    UI_key key;

    UI_size size[UI_AXIS_COUNT]; // semantic size, translated later into actual bounds
    
     // NOTE: padding and child_gap can be negative, not sure if that's useful yet
    UI_padding padding;
    i32 child_gap;

    u32 layout_direction; // for child elements
    u32 flags;
    rect2 bounds; // screen-space, calculated at the end of frame
    v4 color;
    string str;
    string tooltip;
};

typedef enum UI_signal_flags UI_signal_flags;
enum UI_signal_flags
{
    UI_signal_clicked   = (1 << 0), // pressed and released
    UI_signal_hovering  = (1 << 1),
    UI_signal_pressed   = (1 << 2),
    UI_signal_released  = (1 << 3),
};

typedef struct UI_signal UI_signal;
struct UI_signal
{
    UI_signal_flags flags;
};

static b32 UI_Clicked(UI_signal signal)  { return signal.flags & UI_signal_clicked; }
static b32 UI_Hovering(UI_signal signal) { return signal.flags & UI_signal_hovering; }
static b32 UI_Pressed(UI_signal signal)  { return signal.flags & UI_signal_pressed; }
static b32 UI_Released(UI_signal signal) { return signal.flags & UI_signal_released; }

typedef struct UI_hash_slot UI_hash_slot;
struct UI_hash_slot
{
    UI_widget *first;
    UI_widget *last;
};

typedef struct font_info font_info;
struct font_info
{
    i32 ascent;
    i32 descent;
    i32 line_gap;
    
    u32 glyph_count;
    SimpleImage *glyphs;
    u32 *codepoint_map;
};

typedef struct UI_state UI_state;
struct UI_state
{
    MemoryArena *arena;

    u64 build_index;
    MemoryArena *build_arena[2];
    
    UI_hash_slot hash_table[128];

    UI_key hot_widget;
    UI_key active_widget;

    input_state *input;
    CommandBuffer *cmdBuff;
    font_info *font;

    u32 current_parent_index;
    UI_widget *parent[16];

    u32 current_size_index[UI_AXIS_COUNT];
    UI_size size[UI_AXIS_COUNT][16];

    u32 current_direction_index;
    u32 direction[16];

    u32 current_padding_index;
    UI_padding padding[16];

    u32 current_tooltip_index;
    const char *tooltip[16];

    b32 is_tooltip_active;
    string active_tooltip;
    v2 active_tooltip_pos;

    UI_widget *root;
};
#define Member(type, field) (((type *)0)->field)
STATIC_ASSERT(IS_POWER_OF_TWO(ARRAY_LENGTH(Member(UI_state, hash_table))));

static UI_state global_ui_state;

static UI_widget global_nil_widget = {&global_nil_widget, &global_nil_widget, &global_nil_widget, &global_nil_widget, &global_nil_widget};

#define UI_Parent(widget) Defer(UI_PushParent(widget), UI_PopParent())
static void UI_PushParent(UI_widget *widget)
{
    UI_state *ui_state = &global_ui_state;
    
    ui_state->parent[++ui_state->current_parent_index] = widget;
    ASSERT(ui_state->current_parent_index < ARRAY_LENGTH(ui_state->parent));
}
static void UI_PopParent()
{
    UI_state *ui_state = &global_ui_state;
    
    ui_state->current_parent_index--;
    ASSERT(ui_state->current_parent_index < ARRAY_LENGTH(ui_state->parent));
}

#define UI_Size(size, axis) Defer(UI_PushSize(size, axis), UI_PopSize(axis))
#define UI_Width(size) UI_Size(size, UI_x_axis)
#define UI_Height(size) UI_Size(size, UI_y_axis)
static void UI_PushSize(UI_size size, u32 axis)
{
    UI_state *ui_state = &global_ui_state;
    
    ui_state->size[axis][++ui_state->current_size_index[axis]] = size;
    ASSERT(ui_state->current_size_index[axis] < ARRAY_LENGTH(ui_state->size[axis]));
}
static void UI_PopSize(u32 axis)
{
    UI_state *ui_state = &global_ui_state;
    
    ui_state->current_size_index[axis]--;
    ASSERT(ui_state->current_size_index[axis] < ARRAY_LENGTH(ui_state->size[axis]));
}
static UI_size GetTopSize(u32 axis)
{
    u32 index = global_ui_state.current_size_index[axis];
    UI_size result = global_ui_state.size[axis][index];
    return result;
}

#define UI_Direction(direction) Defer(UI_PushDirection(direction), UI_PopDirection())
static void UI_PushDirection(u32 direction)
{
    UI_state *ui_state = &global_ui_state;
    
    ui_state->direction[++ui_state->current_direction_index] = direction;
    ASSERT(ui_state->current_direction_index < ARRAY_LENGTH(ui_state->direction));
}
static void UI_PopDirection()
{
    UI_state *ui_state = &global_ui_state;
    
    ui_state->current_direction_index--;
    ASSERT(ui_state->current_direction_index < ARRAY_LENGTH(ui_state->direction));
}
static u32 GetTopDirection()
{
    u32 index = global_ui_state.current_direction_index;
    u32 result = global_ui_state.direction[index];
    return result;
}

#define UI_Padding(t, r, b, l) Defer(UI_PushPadding(t, r, b, l), UI_PopPadding())
static void UI_PushPadding(i32 top, i32 right, i32 bottom, i32 left)
{
    UI_state *ui_state = &global_ui_state;
    UI_padding padding = {top, right, bottom, left};
    
    ui_state->padding[++ui_state->current_padding_index] = padding;
    ASSERT(ui_state->current_padding_index < ARRAY_LENGTH(ui_state->padding));
}
static void UI_PopPadding()
{
    UI_state *ui_state = &global_ui_state;
    
    ui_state->current_padding_index--;
    ASSERT(ui_state->current_padding_index < ARRAY_LENGTH(ui_state->padding));
}
static UI_padding GetTopPadding()
{
    u32 index = global_ui_state.current_padding_index;
    UI_padding result = global_ui_state.padding[index];
    return result;
}

#define UI_Tooltip(cstr) Defer(UI_PushTooltip(cstr), UI_PopTooltip())
#define UI_Tooltipf(cstr, ...) Defer(UI_PushTooltipf(cstr, __VA_ARGS__), UI_PopTooltip())
static void UI_PushTooltip(const char *cstr)
{
    UI_state *ui_state = &global_ui_state;
    
    ui_state->tooltip[++ui_state->current_tooltip_index] = cstr;
    ASSERT(ui_state->current_tooltip_index < ARRAY_LENGTH(ui_state->tooltip));
}
static void UI_PushTooltipf(const char *fmt, ...)
{
    u8 buffer[4096];
    va_list args;
    va_start(args, fmt);
    u32 length = vsnprintf((char *)buffer, sizeof(buffer), fmt, args);
    va_end(args);

    UI_state *ui_state = &global_ui_state;
    
    ui_state->tooltip[++ui_state->current_tooltip_index] = (char *)buffer;
    ASSERT(ui_state->current_tooltip_index < ARRAY_LENGTH(ui_state->tooltip));
}
static void UI_PopTooltip()
{
    UI_state *ui_state = &global_ui_state;
    
    ui_state->current_tooltip_index--;
    ASSERT(ui_state->current_tooltip_index < ARRAY_LENGTH(ui_state->tooltip));
}
static const char* GetTopTooltip()
{
    u32 index = global_ui_state.current_tooltip_index;
    const char *result = global_ui_state.tooltip[index];
    return result;
}

STATIC_ASSERT(ARRAY_LENGTH(Member(UI_state, build_arena)) == 2);
static MemoryArena* UI_GetBuildArena()
{
    u32 arena_index = global_ui_state.build_index & 1;
    return global_ui_state.build_arena[arena_index];
}

// NOTE: using something that's called FNV-1a
// https://en.wikipedia.org/wiki/Fowler%E2%80%93Noll%E2%80%93Vo_hash_function#FNV-1a_hash
static UI_key GetKeyFromString(string str)
{
    u64 hash = 14695981039346656037ULL;
    
    for (u32 i = 0; i < str.count; i++)
    {
        hash ^= (u8)(str.data[i]);
        hash ^= 1099511628211ULL;
    }
    UI_key result = {hash};
    return result;
}

static b32 KeysMatch(UI_key a, UI_key b)
{
    b32 result = (a.value == b.value);
    return result;
}

static UI_widget* UI_GetParent()
{
    UI_state *ui_state = &global_ui_state;
    
    UI_widget* result = ui_state->parent[ui_state->current_parent_index];
    return result;
}

static b32 WidgetIsNil(UI_widget *widget)
{
    b32 result = (widget == &global_nil_widget) || (widget == 0);
    return result;
}

static UI_widget* GetWidgetFromHashTable(UI_key key)
{
    UI_state *state = &global_ui_state;
    
    u64 hash_value = key.value;
    u32 table_index = hash_value % ARRAY_LENGTH(state->hash_table);
    UI_widget *result = &global_nil_widget;
    for (UI_widget *widget = state->hash_table[table_index].first;
         !WidgetIsNil(widget);
         widget = widget->hash_next)
    {
        if (KeysMatch(widget->key, key))
        {
            result = widget;
            break;
        }
    }

    return result;
}

// TODO: move to memory_arena.h
static string ArenaPushCString(MemoryArena *arena, const char *cstr)
{
    string result = String(0, (u8 *)arena->base + arena->used);
    if (cstr)
    {
        while (*cstr && arena->used < arena->size)
        {
            u8 *ch = arena->used + (u8 *)arena->base;
            *ch = *cstr;
            arena->used++;
            cstr++;
            result.count++;
        }
    }
    return result;
}

static string ArenaPushString(MemoryArena *arena, string str)
{
    u8 *data = ArenaPushArrayNoZero(arena, str.count, u8);
    for (u32 i = 0; i < str.count; i++)
    {
        data[i] = str.data[i];
    }
    string result = String(str.count, data);
    return result;
}


static UI_widget* WidgetFromHashKey(UI_key key, b32 flags, v4 color, string str)
{
    UI_state *state = &global_ui_state;
    
    MemoryArena *arena = state->arena;
    u64 hash_value = key.value;
    u32 table_index = hash_value % ARRAY_LENGTH(state->hash_table);
    UI_widget *result = GetWidgetFromHashTable(key);
    
    if (WidgetIsNil(result))
    {
        result = ArenaPushType(arena, UI_widget);
        result->key = key;
        if (WidgetIsNil(state->hash_table[table_index].first))
        {
            state->hash_table[table_index].first = state->hash_table[table_index].last = result;
            result->hash_next = &global_nil_widget;
            result->hash_prev = &global_nil_widget;
        }
        else
        {
            state->hash_table[table_index].last->hash_next = result;
            result->prev = state->hash_table[table_index].last;
            state->hash_table[table_index].last = result;
            result->hash_next = &global_nil_widget;
        }
        // result->bounds = Rect2MinMax(V2(10000, 10000), V2(10000, 10000)); // for debugging purposes
    }


    UI_widget *parent = UI_GetParent();

    result->key = key;
    result->color = color;
    result->flags = flags;
    result->layout_direction = GetTopDirection();
    result->padding = GetTopPadding();
    result->tooltip = ArenaPushCString(arena, GetTopTooltip());
    
    //
    
    result->size[UI_x_axis] = GetTopSize(UI_x_axis);
    result->size[UI_y_axis] = GetTopSize(UI_y_axis);
    if (flags & UI_draw_text)
    {
        // NOTE: since we sometimes create temporary new strings from format strings,
        // store any string in a build arena
        result->str = ArenaPushString(UI_GetBuildArena(), str);
    }

    if (!WidgetIsNil(parent))
    {
        result->parent = parent;
        if (WidgetIsNil(parent->first))
        {
            parent->first = parent->last = result;
            result->next = &global_nil_widget;
            result->prev = &global_nil_widget;
        }
        else
        {
            parent->last->next = result;
            result->prev = parent->last;
            parent->last = result;
            result->next = &global_nil_widget;
        }
    }
    
    return result;
}

typedef struct split_cstring_for_hashing_result split_cstring_for_hashing_result;
struct split_cstring_for_hashing_result
{
    string for_display;
    string for_hash;
};

static split_cstring_for_hashing_result SplitCStringForHashing(const char *cstr)
{
    string display = String(0, (u8 *)cstr);
    string hash = display;

    b32 string_is_split = false;

    u32 h_count = 0;

    while (*cstr)
    {
        // NOTE: special case for displaying/hashing - if there is ### in the string,
        // then we only hash what comes after and display what came before.
        // It is assumed that the ### pattern can only occur once in the string
        
        if (!string_is_split && cstr[0] == '#')
        {
            h_count++;
            if (h_count == 3)
            {
                h_count = 0;
                display.count -= 2; // Exclude the ### itself from the string
                hash.count = 0;
                hash.data = (u8 *)cstr + 1;
                string_is_split = true;
            }
        }
        else
        {
            h_count = 0;
        }

        if (!string_is_split)
        {
            display.count++;
        }
        hash.count++;
        cstr++;
    }
    
    split_cstring_for_hashing_result result = {display, hash};
    return result;
}


static UI_widget* WidgetFromCString(b32 flags, v4 color, const char *cstr)
{
    UI_state *state = &global_ui_state;

    split_cstring_for_hashing_result split = SplitCStringForHashing(cstr);
    UI_key key = GetKeyFromString(split.for_hash);
    UI_widget *result = WidgetFromHashKey(key, flags, color, split.for_display);
    return result;
};

static void UI_Begin(input_state *input, CommandBuffer *cmdBuff, font_info *font, u32 width, u32 height, UI_padding padding, u32 child_gap)
{
    UI_state *ui_state = &global_ui_state;

    ui_state->is_tooltip_active = false;
    
    ui_state->input = input;
    ui_state->cmdBuff = cmdBuff;
    ui_state->font = font;
    
    if (!ui_state->active_widget.value)
    {
        ui_state->hot_widget.value = 0;
    }

    rect2 bounds = Rect2MinMax(V2(0, 0), V2((f32)width, (f32)height)); //
    UI_widget *screen = WidgetFromCString(0, V4(0, 0, 0, 0), "");
    screen->size[UI_x_axis] = UI_px((f32)width);
    screen->size[UI_y_axis] = UI_px((f32)height);
    screen->padding = padding;
    screen->child_gap = child_gap;
    screen->parent = &global_nil_widget;
    
    screen->bounds = bounds;
    
    //UI_PushParent(screen);

    ui_state->current_parent_index = 0;
    ui_state->parent[0] = screen;

    ui_state->root = screen;
}

static SimpleImage* GetGlyphBitmap(font_info *font, u32 codepoint)
{
    SimpleImage *result = &global_nil_image;
    if (font->glyph_count)
    {
        u32 glyph_index = 0;
        for (u32 i = 0; i < font->glyph_count; i++)
        {
            if (codepoint == font->codepoint_map[i])
            {
                glyph_index = i + 1;
                break;
            }
        }
        result = &font->glyphs[glyph_index];
    }
    return result;
}

static void DrawStringAt(CommandBuffer *cmdBuff, font_info *font, v4 color, rect2 bounds, string text)
{
    f32 dest_font_height = bounds.max.y - bounds.min.y;
    f32 src_font_height = (f32)(font->ascent - font->descent);
    f32 scale = dest_font_height / src_font_height;
    
    v2 min = bounds.min;
    for (u32 char_index = 0; char_index < text.count; char_index++)
    {
        u32 codepoint = text.data[char_index];
        SimpleImage *glyph = GetGlyphBitmap(font, codepoint);
        
        v2 glyph_size = V2((f32)(glyph->width), (f32)(glyph->height));
        v2 scaled_glyph_size = ScaleV2(glyph_size, scale);
        
        v2 offset = V2((f32)glyph->xoff, (f32)(-glyph->height-glyph->yoff));
        v2 scaled_offset = ScaleV2(offset, scale);
        
        v2 min_off = AddV2(min, scaled_offset);
        v2 max_off = AddV2(min_off, scaled_glyph_size);
        RectangleCommand(cmdBuff, color, Rect2MinMax(min_off, max_off), glyph);

        i32 kern_advance = 0;
        if (glyph->kern_table_length && (char_index < text.count-1))
        {
            for (u32 i = 0; i < glyph->kern_table_length; i++)
            {
                if (glyph->kern_table[i].codepoint2 == text.data[char_index+1])
                {
                    kern_advance = glyph->kern_table[i].advance;
                    break;
                }
            }
        }
        
        min.x += (f32)(glyph->advance + kern_advance) * scale;
    }
}

static UI_signal GetSignalFromWidget(UI_widget *widget)
{
    UI_state *ui_state = &global_ui_state;
    
    UI_signal result = {};


    input_state *input = ui_state->input;
    u32 flags = widget->flags;
    UI_key key = widget->key;
    
    v2 mouse_pos = V2((f32)input->mouse_x, (f32)input->mouse_y);
    b32 mouse_inside_widget = IsInRect2(widget->bounds, mouse_pos);
    b32 mouse_went_down = KeyWasPressed(input, INPUT_MOUSE1);
    b32 mouse_went_up = KeyWasReleased(input, INPUT_MOUSE1);
    b32 clicked = false;

    b32 mouse_went_down_inside = mouse_went_down && mouse_inside_widget;
    b32 mouse_went_up_inside = mouse_went_up && mouse_inside_widget;

    if (flags & UI_clickable)
    {
        if (mouse_inside_widget && !ui_state->active_widget.value)
        {
            ui_state->hot_widget = key;
        }

        if (KeysMatch(ui_state->active_widget, key))
        {
            if (mouse_went_up)
            {
                if (mouse_inside_widget && KeysMatch(ui_state->hot_widget, key))
                {
                    clicked = true;
                }
                ui_state->active_widget.value = 0;
            }
        }
        else if (KeysMatch(ui_state->hot_widget, key))
        {
            if (mouse_went_down)
            {
                ui_state->active_widget = key;
            }
        }
    }

    if (mouse_inside_widget && widget->tooltip.count > 0)
    {
        ui_state->is_tooltip_active = true;
        ui_state->active_tooltip = widget->tooltip;
        ui_state->active_tooltip_pos = mouse_pos;
    }


    result.flags = clicked                << 0 |
                   mouse_inside_widget    << 1 |
                   mouse_went_down_inside << 2 |
                   mouse_went_up_inside   << 3;

    return result;
}

static UI_signal UI_Widget(u32 flags, v4 color, const char *cstr)
{
    UI_widget *widget = WidgetFromCString(flags, color, cstr);

    UI_signal result = GetSignalFromWidget(widget);

    return result;
}

static UI_signal UI_Button(v4 color, const char *cstr)
{
    UI_state *ui_state = &global_ui_state;
    
    u32 flags = UI_draw_background | UI_draw_text | UI_clickable;
    UI_signal result = UI_Widget(flags, color, cstr);
    return result;
}

static UI_signal UI_Box(v4 color, const char *cstr)
{
    UI_state *ui_state = &global_ui_state;
    
    u32 flags = UI_draw_background;
    UI_signal result = UI_Widget(flags, color, cstr);
    return result;
}

// TODO: add type checking for functions that take format strings?
static UI_signal UI_Boxf(v4 color, const char *fmt, ...)
{
    UI_state *ui_state = &global_ui_state;
    
    u8 buffer[4096];
    va_list args;
    va_start(args, fmt);
    u32 length = vsnprintf((char *)buffer, sizeof(buffer), fmt, args);
    va_end(args);
    
    u32 flags = UI_draw_background;
    UI_signal result = UI_Widget(flags, color, (char *)buffer);
    return result;
}

static UI_signal UI_Text(v4 color, const char *cstr)
{
    UI_state *ui_state = &global_ui_state;
    
    u32 flags = UI_draw_text;
    UI_signal result = UI_Widget(flags, color, cstr);
    return result;
}

static UI_signal UI_Textf(v4 color, const char *fmt, ...)
{
    UI_state *ui_state = &global_ui_state;
    
    u8 buffer[4096];
    va_list args;
    va_start(args, fmt);
    u32 length = vsnprintf((char *)buffer, sizeof(buffer), fmt, args);
    va_end(args);

    // NOTE: buffer should be null-terminated
    UI_signal result = UI_Text(color, (char *)buffer);
    return result;
}

static void CalculateBounds(rect2 constraint, UI_widget *widget)
{
    UI_state *ui_state = &global_ui_state;

    if (!WidgetIsNil(widget))
    {
        v2 dim = {};
        v2 pos = {};
        for (u32 axis = 0; axis < UI_AXIS_COUNT; axis++)
        {
            UI_size size = widget->size[axis];
            switch (size.kind)
            {
                case UI_Size_Pixels:
                {
                    dim.elem[axis] = size.value;
                } break;
                case UI_Size_Relative:
                {
                    f32 length = widget->parent->bounds.max.elem[axis] - widget->parent->bounds.min.elem[axis];
                    dim.elem[axis] = size.value * length;
                } break;
                default: INVALID_CODE_PATH; break;
            }
        }
        
        if (widget->layout_direction == UI_BOTTOM_TO_TOP)
        {
            pos = constraint.min;
            constraint.min.y += dim.height + widget->parent->child_gap;
        }
        else if (widget->layout_direction == UI_TOP_TO_BOTTOM)
        {
            pos = V2(constraint.min.x, constraint.max.y - dim.height);
            constraint.max.y -= dim.height + widget->parent->child_gap;
        }
        else if (widget->layout_direction == UI_LEFT_TO_RIGHT)
        {
            pos = constraint.min;
            constraint.min.x += dim.width + widget->parent->child_gap;
        }
        else if (widget->layout_direction == UI_RIGHT_TO_LEFT)
        {
            pos = V2(constraint.max.x - dim.width, constraint.min.y);
            constraint.min.x += dim.width + widget->parent->child_gap;
        }

        widget->bounds = Rect2MinDim(pos, dim);
        
        if (!WidgetIsNil(widget->next))
        {
            CalculateBounds(constraint, widget->next);
        }

        if (!WidgetIsNil(widget->first))
        {
            widget->bounds.min.x += widget->padding.left;
            widget->bounds.min.y += widget->padding.bottom;
            widget->bounds.max.x -= widget->padding.right;
            widget->bounds.max.y -= widget->padding.top;
            CalculateBounds(widget->bounds, widget->first);
            widget->bounds.min.x -= widget->padding.left;
            widget->bounds.min.y -= widget->padding.bottom;
            widget->bounds.max.x += widget->padding.right;
            widget->bounds.max.y += widget->padding.top;
        }
    }
}

static void DrawWidget(UI_widget *widget)
{
    UI_state *ui_state = &global_ui_state;

    if (!WidgetIsNil(widget))
    {
        v4 color = widget->color;
        CommandBuffer *cmdBuff = ui_state->cmdBuff;
        font_info *font = ui_state->font;
        rect2 bounds = widget->bounds;
        u32 flags = widget->flags;
        string str = widget->str;

        if (bounds.min.y == 0)
        {
            int breakpoint = 0;
        }

        if (KeysMatch(ui_state->hot_widget, widget->key))
        {
            color = V4(.85f, .85f, .1f, 1);
        }
        if (KeysMatch(ui_state->active_widget, widget->key))
        {
            color = V4(.9f, .05f, .05f, 1);
        }

        if (flags & UI_draw_background)
        {
            RectangleCommand(cmdBuff, color, bounds, 0);
        }

        if (flags & UI_draw_text)
        {
            DrawStringAt(cmdBuff, font, color, bounds, str);
        }

        if (!WidgetIsNil(widget->next))
        {
            DrawWidget(widget->next);
        }

        if (!WidgetIsNil(widget->first))
        {
            DrawWidget(widget->first);
        }
    }
}

static void UI_End()
{
    UI_state *ui_state = &global_ui_state;

    global_ui_state.build_index++;
    ResetArena(UI_GetBuildArena());
    
    // for (u32 i = 0; i < ARRAY_LENGTH(ui_state->hash_table); i++)
    // {
    //     for (UI_widget *widget = ui_state->hash_table[i].first_hash;
    //         !WidgetIsNil(widget);
    //         widget = widget->hash_next)
    //     {

    //     }
    // }

    UI_widget *root = ui_state->root;
    rect2 bounds = root->bounds;
    CalculateBounds(bounds, root);
    DrawWidget(root->first);

    if (ui_state->is_tooltip_active)
    {
        CommandBuffer *cmdBuff = ui_state->cmdBuff;
        font_info *font = ui_state->font;
        v4 color = V4(0.7f, 1, 0.5f, 1);
        bounds = Rect2MinDim(ui_state->active_tooltip_pos, V2(300, 25));
        string str = ui_state->active_tooltip;
        DrawStringAt(cmdBuff, font, color, bounds, str);
    }
    
    return;
}

