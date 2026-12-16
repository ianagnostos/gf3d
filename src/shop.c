#include "simple_logger.h"

#include "gfc_text.h"
#include "gfc_shape.h"

#include "gf2d_font.h"
#include "gf2d_mouse.h"

#include "order.h"
#include "shop.h"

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

static ShopButton buttons[COUNT];

static void shop_draw_button(ShopButton* button);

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