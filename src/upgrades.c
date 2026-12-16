#include <string.h>

#include "simple_logger.h"
#include "simple_json.h"
#include "gfc_config.h"
#include "gfc_text.h"

#include "upgrades.h"

#define MAX_UPGRADES 32
#define MAX_OWNED 32

typedef struct
{
    GFC_TextLine name;
    int level;
}Upgrade;

static Upgrade owned[MAX_OWNED];
static int ownedCount = 0;

static UpgradeData upgradeInfo[MAX_UPGRADES];
static int defCount = 0;

static Upgrade* upgrade_owned_find(const char* name);
static const UpgradeData* upgrade_data_find(const char* name);

void upgrade_reset()
{
    memset(owned, 0, sizeof(owned));
    ownedCount = 0;
}

static int upgrade_abort(SJson* json)
{
    sj_free(json);
    memset(upgradeInfo, 0, sizeof(upgradeInfo));
    defCount = 0;
    return 0;
}

int upgrades_init(const char* filename)
{
    SJson* json;
    SJson* upgradelist;
    SJson* upgrade;
    UpgradeData* data;
    int i, count;

    if (!filename) return 0;
    json = sj_load(filename);
    if (!json)
    {
        slog("upgrades: failed to load %s", filename);
        return 0;
    }

    upgradelist = sj_object_get_value(json, "upgrades");
    if (!upgradelist)
    {
        slog("upgrades: %s has no upgrades array", filename);
        return upgrade_abort(json);
    }

    count = sj_array_get_count(upgradelist);
    if (count > MAX_UPGRADES)
        return upgrade_abort(json);

    for (i = 0; i < count; i++)
    {
        data = &upgradeInfo[i];
        upgrade = sj_array_get_nth(upgradelist, i);
        if (!upgrade)
        {
            slog("upgrades: entry %i is not valid json", i);
            return upgrade_abort(json);
        }
        if (!sj_object_line_value(upgrade, "name", data->name))
        {
            slog("upgrades: entry %i has no name", i);
            return upgrade_abort(json);
        }
        if (!sj_object_line_value(upgrade, "label", data->label))
        {
            slog("upgrades: '%s' has no label", data->name);
            return upgrade_abort(json);
        }
        if (!sj_object_get_value_as_int(upgrade, "cost", &data->cost))
        {
            slog("upgrades: '%s' has no cost", data->name);
            return upgrade_abort(json);
        }
        if (!sj_object_get_value_as_int(upgrade, "maxLevel", &data->maxLevel))
        {
            slog("upgrades: '%s' has no maxLevel", data->name);
            return upgrade_abort(json);
        }
        if (!sj_object_get_value_as_float(upgrade, "value", &data->value))
        {
            slog("upgrades: '%s' has no value", data->name);
            return upgrade_abort(json);
        }

        data->costIncrease = 0;
        sj_object_get_value_as_int(upgrade, "costIncrease", &data->costIncrease);
        if (!sj_object_line_value(upgrade, "description", data->description))
            gfc_line_clear(data->description);

        slog("upgrade loaded: %s ($%i +%i/level, max %i)", data->name, data->cost, data->costIncrease, data->maxLevel);
    }

    defCount = count;
    sj_free(json);
    return 1;
}

void upgrade_add(const char* name)
{
    Upgrade* up;
    if (!name) return;

    up = upgrade_owned_find(name);
    if (!up)
    {
        up = &owned[ownedCount++];
        gfc_line_cpy(up->name, name);
    }
    up->level++;
    slog("upgrade: %s is now level %i", name, up->level);
}

int upgrade_level(const char* name)
{
    Upgrade* up = upgrade_owned_find(name);
    if (!up) return 0;
    return up->level;
}

int upgrade_def_count()
{
    return defCount;
}

const UpgradeData* upgrade_def_get(int index)
{
    if ((index < 0) || (index >= defCount)) return NULL;
    return &upgradeInfo[index];
}

int upgrade_next_cost(const UpgradeData* data)
{
    if (!data) return 0;
    return data->cost + data->costIncrease * upgrade_level(data->name);
}

int upgrade_exists(const char* name)
{
    if (upgrade_data_find(name)) return 1;
    return 0;
}

float upgrade_effect(const char* name)
{
    const UpgradeData* data = upgrade_data_find(name);
    if (!data) return 0;
    return upgrade_level(name) * data->value;
}

static const UpgradeData* upgrade_data_find(const char* name)
{
    int i;
    if (!name) return NULL;
    for (i = 0; i < defCount; i++)
    {
        if (gfc_line_cmp(upgradeInfo[i].name, name) == 0) return &upgradeInfo[i];
    }
    return NULL;
}

static Upgrade* upgrade_owned_find(const char* name)
{
    if (!name) return NULL;
    for (int i = 0; i < ownedCount; i++)
    {
        if (gfc_line_cmp(owned[i].name, name) == 0) 
            return &owned[i];
    }
    return NULL;
}