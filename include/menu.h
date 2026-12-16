#ifndef __MENU_H__
#define __MENU_H__

typedef enum
{
    MENU_NONE,
    MENU_PLAY,
    MENU_QUIT
}MenuResult;

//call once after the font system is up
void menu_init();

void menu_draw();

//handle mouse clicks on the menu, return what player clicked
MenuResult menu_update();

int menu_get_player_count();

#endif