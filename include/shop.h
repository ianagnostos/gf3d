#ifndef __SHOP_H__
#define __SHOP_H__

typedef enum
{
    SHOP_NONE,
    SHOP_NEXT_DAY,
    SHOP_QUIT
}ShopResult;

//call after font system init
void shop_init();

//handle mouse clicks on the menu, return what player clicked
ShopResult shop_update();

void shop_draw();

#endif