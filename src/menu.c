#include "simple_logger.h"

#include "gfc_text.h"
#include "gfc_shape.h"

#include "gf2d_font.h"

#include "menu.h"
#include "sfx.h"
typedef struct
{
    GFC_TextLine label;
    GFC_Rect     box;
}MenuButton;

enum
{
    PLAY,
    PLAYERS,
    QUIT,
    COUNT
};

static MenuButton buttons[COUNT];
static int playerCount = 1;

static void menu_set_player_label();

void menu_init()
{
    gfc_line_cpy(buttons[PLAY].label, "Play");
    buttons[PLAY].box = gfc_rect(540, 300, 200, 40);

    menu_set_player_label();
    buttons[PLAYERS].box = gfc_rect(540, 360, 200, 40);

    gfc_line_cpy(buttons[QUIT].label, "Quit");
    buttons[QUIT].box = gfc_rect(540, 420, 200, 40);
}

static void menu_set_player_label()
{
    gfc_line_sprintf(buttons[PLAYERS].label, "Players: %i", playerCount);
}

void menu_draw()
{
    int i;
    GFC_Vector2D pos;
    GFC_Color color;

    gf2d_font_draw_line_tag("COOKED UP", FT_H1, GFC_COLOR_WHITE, gfc_vector2d(500, 200));

    for (i = 0; i < COUNT; i++)
    {
        color = GFC_COLOR_WHITE;
        if (gf2d_mouse_in_rect(buttons[i].box)) color = GFC_COLOR_YELLOW;

        pos = gfc_vector2d(buttons[i].box.x + 10, buttons[i].box.y + 5);
        gf2d_font_draw_line_tag(buttons[i].label, FT_H1, color, pos);
    }
}

MenuResult menu_update()
{
    if (!gf2d_mouse_button_pressed(0)) return MENU_NONE;

    for (int i = 0; i < COUNT; i++)
    {
        if (gf2d_mouse_in_rect(buttons[i].box)) sfx_play("pickup");
    }

    if (gf2d_mouse_in_rect(buttons[PLAY].box)) return MENU_PLAY;

    if (gf2d_mouse_in_rect(buttons[PLAYERS].box))
    {
        if (playerCount == 1) 
            playerCount = 2;
        else playerCount = 1;
        menu_set_player_label();
        return MENU_NONE;
    }

    if (gf2d_mouse_in_rect(buttons[QUIT].box)) return MENU_QUIT;

    return MENU_NONE;
}

int menu_get_player_count()
{
    return playerCount;
}