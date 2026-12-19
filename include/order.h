#ifndef __ORDER_H_
#define __ORDER_H_

#include "gf3d_entity.h"

//loads recipes from a def file and resets orders and score.
//CALL AFTER ITEMS.DEF LOADED
int orders_init(const char* recipeFile);

//counts down orders, expires if time runs out, and spawn new ones if enough time passed
void order_update(float dt);

//checks plate against current orders, returns 1 if valid (order closed and player given score), 0 if invalid
int order_serve(Entity* plateEnt);  

//checks a plate against a tables specific order, returns 1 if it matched and was scored
int order_serve_at(int index, Entity* plateEnt);

//draws score HUD and orders HUD
void order_draw();

//returns players score
int order_get_score();

//clear every order and restart the spawn timer, score is kept
void order_new_day();

//score goes back to 0 and the day is reset
void order_new_game();

//return 1 if day over, 0 if not
int order_day_over();

//move on to the next day, money is kept
void order_next_day();

//the current day number, starting at 1
int order_get_day();

//takes money if there is enough, returns 1 if it was spent, 0 if not enough
int order_spend(int amount);

// return how much patience order has left as percent 0 to 1, -1 if order inactive
float order_get_patience_percent(int index);

#endif

