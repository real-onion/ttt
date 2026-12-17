/*
ttt.c - declaration of the function that gets called by the platform layer every
frame. This is also a convinient place to switch out the update function
for a different one of some other project.

2023-09-29, onion
*/

#define STB_SPRINTF_IMPLEMENTATION
#define STB_SPRINTF_STATIC
#include "../third_party/stb_sprintf.h"

#include "../base/base.h"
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
