#include "simple_logger.h"

#include "gfc_text.h"
#include "gfc_shape.h"

#include "gf2d_font.h"
#include "gf2d_mouse.h"

#include "order.h"
#include "shop.h"
#include "upgrades.h"

typedef struct
{
    GFC_TextLine label;
    GFC_Rect     box;
}ShopButton;

enum
{
    NEXT_DAY,
    QUIT,
    COUNT
};

#define ROW_X       200
#define ROW_Y       260
#define ROW_SPACING 45
#define ROW_W       700
#define ROW_H       40

static ShopButton buttons[COUNT];

static void shop_draw_button(ShopButton* button);
static GFC_Rect shop_row_box(int index);
static void shop_draw_upgrade(int index);
static void shop_buy(int index);

void shop_init()
{
    gfc_line_cpy(buttons[NEXT_DAY].label, "Start next day");
    buttons[NEXT_DAY].box = gfc_rect(380, 600, 300, 40);

    gfc_line_cpy(buttons[QUIT].label, "Quit to menu");
    buttons[QUIT].box = gfc_rect(380, 660, 300, 40);
}

ShopResult shop_update()
{
    if (!gf2d_mouse_button_pressed(0)) return SHOP_NONE;

    for (int i = 0; i < upgrade_def_count(); i++)
    {
        if (gf2d_mouse_in_rect(shop_row_box(i)))
        {
            shop_buy(i);
            return SHOP_NONE;
        }
    }

    if (gf2d_mouse_in_rect(buttons[NEXT_DAY].box)) return SHOP_NEXT_DAY;
    if (gf2d_mouse_in_rect(buttons[QUIT].box)) return SHOP_QUIT;

    return SHOP_NONE;
}

void shop_draw()
{
    GFC_TextLine text;
    int i;

    gfc_line_sprintf(text, "Day %i complete", order_get_day());
    gf2d_font_draw_line_tag(text, FT_H1, GFC_COLOR_WHITE, gfc_vector2d(380, 150));

    gfc_line_sprintf(text, "Money: $%i", order_get_score());
    gf2d_font_draw_line_tag(text, FT_H1, GFC_COLOR_WHITE, gfc_vector2d(380, 200));

    for (i = 0; i < upgrade_def_count(); i++)
    {
        shop_draw_upgrade(i);
    }

    for (i = 0; i < COUNT; i++)
    {
        shop_draw_button(&buttons[i]);
    }
}

static void shop_draw_button(ShopButton* button)
{
    GFC_TextLine text;
    GFC_Color color;

    if (gf2d_mouse_in_rect(button->box))
    {
        gfc_line_sprintf(text, "> %s", button->label);
        color = GFC_COLOR_YELLOW;
    }
    else
    {
        gfc_line_cpy(text, button->label);
        color = GFC_COLOR_WHITE;
    }
    gf2d_font_draw_line_tag(text, FT_H1, color, gfc_vector2d(button->box.x + 10, button->box.y + 5));
}

static GFC_Rect shop_row_box(int index)
{
    return gfc_rect(ROW_X, ROW_Y + index * ROW_SPACING, ROW_W, ROW_H);
}

static void shop_draw_upgrade(int index)
{
    const UpgradeData* data;
    GFC_TextLine text;
    GFC_TextLine prefix;
    GFC_Color color;
    GFC_Rect box;
    int level, cost, money;

    data = upgrade_def_get(index);
    if (!data) return;
    level = upgrade_level(data->name);
    cost = upgrade_next_cost(data);
    money = order_get_score();
    box = shop_row_box(index);

    gfc_line_clear(prefix);
    if (gf2d_mouse_in_rect(box)) gfc_line_cpy(prefix, "> ");

    if (cost > money)
    {
        gfc_line_sprintf(text, "%s%s  $%i  (%i/%i) ", prefix, data->label, cost, level, data->maxLevel);
        color = GFC_COLOR_GREY;
    }
    else
    {
        gfc_line_sprintf(text, "%s%s  $%i  (%i/%i)", prefix, data->label, cost, level, data->maxLevel);
        if (prefix[0] != '\0') color = GFC_COLOR_YELLOW;
        else color = GFC_COLOR_WHITE;
    }
    gf2d_font_draw_line_tag(text, FT_H1, color, gfc_vector2d(box.x + 10, box.y + 5));
}

static void shop_buy(int index)
{
    const UpgradeData* data;
    int cost;

    data = upgrade_def_get(index);
    if (!data) return;
    if (upgrade_level(data->name) >= data->maxLevel) return;

    cost = upgrade_next_cost(data);
    if (!order_spend(cost)) return;

    upgrade_add(data->name);
    slog("shop: bought %s for $%i", data->label, cost);
}