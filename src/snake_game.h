/*
snake_game.h - good old snake game made for coding practice
2023-07-29, onion
*/

#define MAX_SNAKE_LENGTH 128

typedef struct
{
    u32 field_width;
    u32 field_height;
    
    v2i snake_segments[MAX_SNAKE_LENGTH];
    u32 snake_length;
    u32 snake_start;
    
    v2i fruit_pos;
    v2i snake_direction;

    b32 initialized;
} SnakeGameState;


i32 UpdateSnakeGameState(MemoryArena *arena, SnakeGameState *state)
{
    if (!state->initialized)
    {
        i32 field_width = 10;
        i32 field_height = 10;
        
        state->field_width = field_width;
        state->field_height = field_height;

        v2i p1 = V2i(field_width/2, field_height/2);
        v2i p2 = V2i(p1.x+1, p1.y);

        state->snake_length = 2;
        state->snake_segments[0] = p2;
        state->snake_segments[1] = p1;
        state->snake_start = 1;

        state->fruit_pos = V2i(1, 1);

        state->snake_direction = V2i(-1, 0);

        state->initialized = true;
    }
    
    v2i head = state->snake_segments[state->snake_start];
    v2i p1 = V2i(head.x + state->snake_direction.x, head.y + state->snake_direction.y);
    
    if (p1.x < 0 ||
        p1.x >= (i32)state->field_width ||
        p1.y < 0 ||
        p1.y >= (i32)state->field_height)
    {
        return 1; // out of bounds
    }
    
    b32 occupied_by_snake = false;
    u32 index = state->snake_start;
    for (u32 i = 0; i < state->snake_length-1; i++)
    {
        if (p1.x == state->snake_segments[index].x &&
            p1.y == state->snake_segments[index].y)
        {
            occupied_by_snake = true;
            break;
        }
        index = (index-1) % MAX_SNAKE_LENGTH;
    }
    
    if (occupied_by_snake)
    {
        return 2; // snake has bitten itself :(
    }
    
    b32 occupied_by_fruit = false;
    v2i fruit = state->fruit_pos;
    if (fruit.x == p1.x && fruit.y == p1.y)
    {
        occupied_by_fruit = true;
    }
    ++state->snake_start;
    state->snake_start %= MAX_SNAKE_LENGTH;
    state->snake_segments[state->snake_start] = p1;
    if (occupied_by_fruit)
    {
        if (state->snake_length < MAX_SNAKE_LENGTH)
        {
            state->snake_length++;
        }
        
        v2i *p = &state->fruit_pos;
        u32 attempts = 10000;
        while (attempts--)
        {
            p->x = QuickRandomU32() % state->field_width;
            p->y = QuickRandomU32() % state->field_height;
            
            occupied_by_snake = false;
            index = state->snake_start;
            for (u32 i = 0; i < state->snake_length; i++)
            {
                if (p->x == state->snake_segments[index].x &&
                    p->y == state->snake_segments[index].y)
                {
                    occupied_by_snake = true;
                    break;
                }
                index = (index-1) % MAX_SNAKE_LENGTH;
            }

            if (!occupied_by_snake)
            {
                break;
            }
        }
        
    }
    
    return 0;
}

