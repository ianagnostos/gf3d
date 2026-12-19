#include <SDL.h>            

#include "simple_json.h"
#include "simple_logger.h"

#include "gfc_input.h"
#include "gfc_config_def.h"
#include "gfc_vector.h"
#include "gfc_matrix.h"
#include "gfc_audio.h"
#include "gfc_string.h"
#include "gfc_actions.h"

#include "gf2d_sprite.h"
#include "gf2d_font.h"
#include "gf2d_actor.h"
#include "gf2d_mouse.h"

#include "gf3d_vgraphics.h"
#include "gf3d_pipeline.h"
#include "gf3d_swapchain.h"
#include "gf3d_model.h"

#include "gf3d_entity.h"
#include "player.h"
#include "level.h"
#include "item.h"
#include "station.h"
#include "fridge.h"
#include "draw_3d.h"

#include "order.h"
#include "menu.h"
#include "shop.h"
#include "upgrades.h"
#include "sfx.h"

extern int __DEBUG;

static int _done = 0;
static Uint32 frame_delay = 33;
static float fps = 0;

typedef enum
{
    MENU, 
    PLAYING, 
    SHOP
}GameState;

static GameState gameState = MENU;

float dt = 0.033f;

void parse_arguments(int argc,char *argv[]);
void game_frame_delay();
static int world_start(int playerCount);
static void world_clear();
static int kitchen_load(const char* filename);
static void update_music();
static void update_lights();

void exitGame()
{
    _done = 1;
}


int main(int argc,char *argv[])
{

    Level* level;
    MenuResult menuResult; 
    ShopResult shopResult;
    Uint64 NOW;
    Uint64 LAST = 0;
  
    //initializtion    
    parse_arguments(argc,argv);
    init_logger("gf3d.log",0);
    slog("gf3d begin");

    gfc_config_def_init();
    gfc_action_init(1024);

    //gf3d init
    gf3d_vgraphics_init("config/setup.cfg");
    gfc_sound_init_config("config/audio.cfg");
    gfc_input_init("config/input.cfg");
    gf2d_font_init("config/font.cfg");
    menu_init();
    shop_init();
    gf2d_actor_init(1000);
    draw_3d_init();
    entity_init(1000);

    //game defs
    gfc_config_def_load("defs/items.def");
    slog("item defs loaded");
    gfc_config_def_load("defs/stations.def");
    slog("station defs loaded");
    
    if (!orders_init("defs/recipes.def"))
    {
        slog("recipe defs failed to load");
        slog_sync();
        return 1;
    }
    else
        slog("recipe defs loaded");

    if (!upgrades_init("defs/shop.def"))
    {
        slog("shop defs failed to load");
        slog_sync();
        return 1;
    }
    else
        slog("shop defs loaded");

    if (!sfx_init("defs/sounds.def"))
    {
        slog("sound defs failed to load");
        slog_sync();
        return 1;
    }
    else
        slog("sound defs loaded");

    //game init
    srand(SDL_GetTicks());
    gf2d_mouse_load("actors/mouse.actor");
    level = level_load("levels/level.json");
    slog_sync();

    NOW = SDL_GetPerformanceCounter();

    // main game loop    
    while(!_done)
    {
        LAST = NOW;
        NOW = SDL_GetPerformanceCounter();

        dt = (float)(NOW - LAST) / (float)SDL_GetPerformanceFrequency();
        if (dt > 0.05f) dt = 0.05f; //avoid hitches

        SDL_JoystickUpdate();
        gfc_input_update();
        gf2d_mouse_update();
        gf2d_font_update();

        switch (gameState)
        {
            case PLAYING:
                if (gfc_input_command_pressed("menu_back"))
                {
                    world_clear();
                    gameState = MENU;
                    break;
                }
                station_clear_highlights();
                entity_system_update();
                entity_system_think();
                order_update(dt);
                powerup_update(dt);
                if (order_day_over())
                {
                    world_clear();
                    gameState = SHOP;
                    slog("day over, going to shop");
                }
                break;
            case MENU:
                menuResult = menu_update();
                if (menuResult == MENU_QUIT) _done = 1;
                if (menuResult == MENU_PLAY)
                {
                    order_new_game();
                    upgrade_reset();
                    if (world_start(menu_get_player_count()))
                        gameState = PLAYING;
                }
                break;
            case SHOP:
                shopResult = shop_update();
                if (shopResult == SHOP_NEXT_DAY)
                {
                    order_next_day();
                    if (world_start(menu_get_player_count()))
                        gameState = PLAYING;
                    else
                        gameState = MENU;
                }
                if (shopResult == SHOP_QUIT)
                {
                    gameState = MENU;
                }
                break;
        }
        
        gf3d_vgraphics_render_start();
        switch (gameState)
        {
            case PLAYING:
                slog_sync();
                update_lights();
                level_draw(level);
                station_lights();
                entity_system_draw();
                order_draw();
                powerup_hud_draw();
                break;
            case MENU:
                menu_draw();
                break;
            case SHOP:
                shop_draw();
                break;
        }
        update_music();
        gf2d_mouse_draw();
        gf3d_vgraphics_render_end();

        if (gfc_input_command_down("exit"))_done = 1; // exit condition
        game_frame_delay();
    }    
    vkDeviceWaitIdle(gf3d_vgraphics_get_default_logical_device());    
    //cleanup
    slog("gf3d program end");
    exit(0);
    slog_sync();
    return 0;
}

void parse_arguments(int argc,char *argv[])
{
    int a;

    for (a = 1; a < argc;a++)
    {
        if (strcmp(argv[a],"--debug") == 0)
        {
            __DEBUG = 1;
        }
    }    
}

void game_frame_delay()
{
    Uint32 diff;
    static Uint32 now;
    static Uint32 then;

    then = now;
    slog_sync();// make sure logs get written when we have time to write it
    now = SDL_GetTicks();
    diff = (now - then);
    if (diff < frame_delay)
    {
        SDL_Delay(frame_delay - diff);
    }
    fps = 1000.0/MAX(SDL_GetTicks() - then,0.001);
}

static int world_start(int playerCount)
{
    if (!kitchen_load("levels/kitchen.json"))
    {
        world_clear();
        return 0;
    }
    player_spawn(gfc_vector3d(35, 35, 4), 1);
    if (playerCount == 2)
        player_spawn(gfc_vector3d(25, 35, 4), 2);
    slog("world started with %i players", playerCount);

    station_spawn_powerup("energy_drink");
    //station_spawn_powerup("double_money");
    //station_spawn_powerup("faster_cutting");
    //station_spawn_powerup("time_stop");
    station_spawn_powerup("to_go");
    return 1;
}

static void world_clear()
{
    entity_free_all();
    powerup_reset();
    slog("world cleared");
}

static int kitchen_load(const char* filename)
{
    SJson* json;
    SJson* list;
    SJson* entry;
    GFC_TextLine name;
    GFC_TextLine unlock;
    GFC_Vector3D position;
    int i, count;

    if (!filename) return 0;
    json = sj_load(filename);
    if (!json)
    {
        slog("failed to load %s", filename);
        return 0;
    }

    list = sj_object_get_value(json, "stations");

    count = sj_array_get_count(list);
    for (i = 0; i < count; i++)
    {
        entry = sj_array_get_nth(list, i);
        if (!entry)
        {
            slog("entry %i is not valid json", i);
            sj_free(json);
            return 0;
        }

        if (!sj_object_line_value(entry, "name", name))
        {
            slog("entry %i has no name", i);
            sj_free(json);
            return 0;
        }

        if(!sj_object_get_vector3d(entry, "position", &position))
        {
            slog("entry (%s) has no position", name);
            sj_free(json);
            return 0;
        }

        if (sj_object_line_value(entry, "unlock", unlock))
        {
            if (!upgrade_level(unlock)) gfc_line_cpy(name, "counter");
        }

        if (!station_spawn(name, position))
        {
            slog("entry %i (%s) failed to spawn", i, name);
            sj_free(json);
            return 0;
        }
    }

    sj_free(json);
    slog("kitchen: spawned %i stations from %s", count, filename);
    return 1;
}

static void update_music()
{
    if (gameState == MENU) sfx_music_play("menu");
    if (gameState == PLAYING) sfx_music_play("kitchen");
    if (gameState == SHOP) sfx_music_play("menu");
}

static void update_lights()
{
    gf3d_light_clear();
    gf3d_add_point_light(gfc_vector3d(55, -25, 30), 100, gfc_color(1.0f, 0.82f, 0.90f, 1), 0.8f);
    gf3d_add_point_light(gfc_vector3d(5, -25, 30), 100, gfc_color(1.0f, 0.82f, 0.90f, 1), 0.8f);
    gf3d_add_point_light(gfc_vector3d(55, 25, 30), 100, gfc_color(1.0f, 0.82f, 0.90f, 1), 0.8f);
    gf3d_add_point_light(gfc_vector3d(5, 25, 30), 100, gfc_color(1.0f, 0.82f, 0.90f, 1), 0.8f);
    gf3d_add_point_light(gfc_vector3d(-50, -25, 30), 100, gfc_color(1.0f, 0.88f, 0.82f, 1), 0.8f);
    gf3d_add_point_light(gfc_vector3d(-50, 25, 30), 100, gfc_color(1.0f, 0.88f, 0.82f, 1), 0.8f);
    station_lights();
}

/*eol@eof*/
