#ifndef __UPGRADE_H__
#define __UPGRADE_H__

#include "gfc_text.h"

typedef struct
{
    GFC_TextLine name;          //id used by code and kitchen.json
    GFC_TextLine label;         //what the shop shows
    GFC_TextLine description;
    int   cost;                 //price of level 1
    int   costIncrease;         //added per level already owned
    int   maxLevel;
    float value;                //strength of one level, 0.2 = 20%
}UpgradeData;

//load the upgrade list, called once at startup
int upgrades_init(const char* filename);

//forget everything bought
void upgrade_reset();

//given name of the upgrade, adds one level to the upgrade
void upgrade_add(const char* name);

//given name of the upgrade, returns how many times its been upgraded, 0 if never bought
int upgrade_level(const char* name);

//how many upgrades the def file had
int upgrade_def_count();

//given index, gets one upgrade from def file list
const UpgradeData* upgrade_def_get(int index);

//returns what the next level of an upgrade costs
int upgrade_next_cost(const UpgradeData* data);

//check that an upgrade name is in the def file, return 1 if it exists, 0 if not
int upgrade_exists(const char* name);

//return total effect of an upgrade (level * value), 0 if not owned or real
float upgrade_effect(const char* name);
#endif