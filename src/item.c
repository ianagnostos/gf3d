#include "simple_logger.h"

#include "gfc_config_def.h"
#include "simple_json.h"
#include "gf2d_font.h"

#include "gfc_config.h"
#include "item.h"
#include "player.h"
#include "station.h"
#include "upgrades.h"
#include "sfx.h"


#define INGREDIENT_SIZE_ON_PLATE 2.0f
#define INGREDIENT_HEIGHT_ON_PLATE 1.5f

#define MAX_POWERUPS     8
#define POWERUP_HUD_X           980
#define POWERUP_HUD_Y           10
#define POWERUP_HUD_LINE_HEIGHT 35

#define POWERUP_ROLL_EVERY      30.0f   //seconds between spawn rolls
#define POWERUP_BASE_CHANCE     0.10f   //chance per roll before lucky charm
#define POWERUP_COUNT      5

static const char* powerupTypes[POWERUP_COUNT] =
{
	"energy_drink", "faster_cutting", "time_stop", "double_money", "to_go"
};

typedef struct
{
	int          active;
	GFC_TextLine name;          
	GFC_TextLine label;
	float        timeLeft;    
	int          charges;     
	float        value;         
	Entity*		 player;        
}Powerup;

static Powerup actives[MAX_POWERUPS];
static float   rollTimer = POWERUP_ROLL_EVERY;
static Model* ingredientModel = NULL;

//plate
static int plate_can_add(Entity* plate, Entity* ingredient);
void plate_clear(Entity* plate);

//powerups
static Powerup* powerup_find(const char* name);
static Powerup* powerup_free_slot();
static void powerup_spawn_random();


Entity* spawn_item(const char* itemName, GFC_Vector3D position)
{
	SJson* itemdef;
	Entity* self;
	ItemData* data;
	GFC_Vector3D scale;
	const char* str;
	short int choppable = 0, isPlate = 0, isPowerup = 0, cookable = 0, fryable = 0;

	if (!itemName) return NULL;

	itemdef = gfc_config_def_get_by_name("items", itemName);
	if (!itemdef)
	{
		slog("cannot load item named: %s", itemName);
		return NULL;
	}

	self = entity_new();
	if (!self) return NULL;

	data = gfc_allocate_array(sizeof(ItemData), 1);
	if (!data)
	{
		entity_free(self);
		return NULL;
	}

	str = sj_object_get_string(itemdef, "model");
	if (str)
	{
		self->model = model_load(str);
	}

	//self->think = item_think;
	self->bounds = gfc_box_from_config(sj_object_get_value(itemdef, "bounds"));
	self->data = data;
	if (sj_object_get_vector3d(itemdef, "scale", &scale))
		self->scale = scale;
	else
		self->scale = gfc_vector3d(1, 1, 1);
	self->solid = 0;
	self->position = position;
	self->free = item_free;
	self->color = sj_object_get_color(itemdef, "color");

	if (data)
	{
		gfc_line_cpy(data->name, itemName);
		data->state = ITEM_RAW;
		sj_get_bool_value(sj_object_get_value(itemdef, "choppable"), &choppable);
		data->choppable = choppable;
		data->choppedColor = sj_object_get_color(itemdef, "choppedColor");
		sj_get_bool_value(sj_object_get_value(itemdef, "cookable"), &cookable);
		data->cookable = cookable;
		sj_get_bool_value(sj_object_get_value(itemdef, "fryable"), &fryable);
		data->fryable = fryable;
		data->cookedColor = sj_object_get_color(itemdef, "cookedColor");
		data->burntColor = sj_object_get_color(itemdef, "burntColor");
		sj_get_bool_value(sj_object_get_value(itemdef, "plate"), &isPlate);
		data->isPlate = isPlate;
		if (data->isPlate)
		{
			data->dirtyColor = sj_object_get_color(itemdef, "dirtyColor");
			data->isDirty = 0;
			self->draw = plate_draw;
		}
		sj_get_bool_value(sj_object_get_value(itemdef, "powerup"), &isPowerup);
		data->isPowerup = isPowerup;
	}
	return self;
}

void item_free(Entity* self)
{
	ItemData* data;
	if ((!self) || (!self->data)) return;
	data = (ItemData*)self->data;
	free(data);
	self->data = NULL;
}

ItemData* item_get_data(Entity* item)
{
	if ((!item) || (!item->_inuse)) return NULL;
	return item->data;
}

int item_is_plate(Entity* item)
{
	ItemData* data = item_get_data(item);
	if (!data)
	{
		slog("unable to get item data");
		return 0;
	}
	return data->isPlate;
}

int plate_ingredient_count(Entity* plate)
{
	ItemData* data = item_get_data(plate);
	if ((!data) || (!data->isPlate)) return 0;
	return data->ingredientCount;
}

int plate_add(Entity* plate, Entity* ingredient)
{
	ItemData* plateData;
	ItemData* ingredientData;
	int index;
	if (!plate_can_add(plate, ingredient)) return 0;
	plateData = item_get_data(plate);
	ingredientData = item_get_data(ingredient);
	index = plateData->ingredientCount++;
	gfc_line_cpy(plateData->ingredientName[index], ingredientData->name);
	plateData->ingredientState[index] = ingredientData->state;
	plateData->ingredientColor[index] = ingredient->color;
	return 1;
}

int plate_draw(Entity* self)
{
	ItemData* data;
	GFC_Matrix4 ingredientMatrix;
	//ingredient positions on plate 
	float offset_x[MAX_INGREDIENTS] = { -1.25f, 1.25f, -1.25f, 1.25f };
	float offset_y[MAX_INGREDIENTS] = { -1.25f, -1.25f, 1.25f, 1.25f };

	if (!self) return 0;

	data = (ItemData*)self->data;
	if ((!data) || (!data->ingredientCount)) return 0;
	
	if (!ingredientModel)
	{
		ingredientModel = model_load("models/primitives/cube.model");
		if (!ingredientModel)
		{
			slog("no ingredient model found");
			return 0;
		}
	}

	for (int i = 0; i < data->ingredientCount; i++)
	{
		gfc_matrix4_from_vectors(ingredientMatrix,
			gfc_vector3d(self->position.x + offset_x[i], self->position.y + offset_y[i], self->position.z + 1.5f),
			gfc_vector3d(0, 0, 0),
			gfc_vector3d(2, 2, 2));
		gf3d_model_queue_render(ingredientModel, ingredientMatrix, data->ingredientColor[i]);
	}
	return 0;
}

//plate
static int plate_can_add(Entity* plate, Entity* ingredient)
{
	ItemData* plateData = item_get_data(plate);
	ItemData* ingredientData = item_get_data(ingredient);
	//if there isnt a plate, or ingredient return. If plate or ingredient is not plate or ingredient return
	if ((!plateData) || (!ingredientData) || (!plateData->isPlate) || (ingredientData->isPlate)) return 0;
	//dirty plate can't hold food
	if (plateData->isDirty) return 0;
	//if plate is full return
	if (plateData->ingredientCount >= MAX_INGREDIENTS) return 0;
	//food that needs chopping or cooking can't go on when raw
	if (((ingredientData->choppable) || (ingredientData->cookable)) && (ingredientData->state == ITEM_RAW)) return 0;
	//fryable food must be cooked
	if ((ingredientData->fryable) && (ingredientData->state != ITEM_COOKED)) return 0;
	//burnt food is never allowed
	if (ingredientData->state == ITEM_BURNT) return 0;
	return 1;
}

void plate_clear(Entity* plate)
{
	ItemData* data = item_get_data(plate);
	if ((!data) || (!data->isPlate)) return;

	data->ingredientCount = 0;
	memset(data->ingredientName, 0, sizeof(data->ingredientName));
	memset(data->ingredientState, 0, sizeof(data->ingredientState));
	memset(data->ingredientColor, 0, sizeof(data->ingredientColor));
}

void plate_make_dirty(Entity* plate)
{
	ItemData* data = item_get_data(plate);
	if ((!data) || (!data->isPlate)) return;
	data->isDirty = 1;
	plate->color = data->dirtyColor;
}

int plate_is_dirty(Entity* item)
{
	ItemData* data = item_get_data(item);
	return (data) && (data->isDirty);
}

//powerups
void powerup_activate(const char* name, Entity* player)
{
	SJson* def;
	Powerup* power;
	GFC_TextLine label;
	float duration = 0, value = 0;
	int charges = 0;

	if (!name) return;
	def = gfc_config_def_get_by_name("items", name);
	if (!def)
	{
		slog("no item def named %s", name);
		return;
	}
	sj_object_line_value(def, "label", label);
	sj_object_get_value_as_float(def, "value", &value);
	sj_object_get_value_as_float(def, "duration", &duration);
	sj_object_get_value_as_int(def, "charges", &charges);

	power = powerup_find(name);
	if (!power)
	{
		power = powerup_free_slot();
		if (!power) return;
		power->active = 1;
		gfc_line_cpy(power->name, name);
		gfc_line_cpy(power->label, label);
		power->charges = 0;
	}
	power->timeLeft = duration;
	power->charges += charges;
	power->value = value;
	power->player = player;
	sfx_play("pickup");
	slog("%s active", name);
}

void powerup_update(float dt)
{
	float chance;
	for (int i = 0; i < MAX_POWERUPS; i++)
	{
		if (!actives[i].active) continue;
		if (actives[i].charges > 0) continue;
		actives[i].timeLeft -= dt;
		if (actives[i].timeLeft <= 0)
		{
			slog("%s expired", actives[i].name);
			actives[i].active = 0;
		}
	}

	rollTimer -= dt;
	if (rollTimer > 0) return;
	rollTimer = POWERUP_ROLL_EVERY;
	chance = POWERUP_BASE_CHANCE + upgrade_effect("powerup_chance");
	if (gfc_random() < chance) powerup_spawn_random();
}

void powerup_hud_draw()
{
	GFC_TextLine text;
	int line = 0;

	for (int i = 0; i < MAX_POWERUPS; i++)
	{
		if (!actives[i].active) continue;
		if (actives[i].charges > 0)
			gfc_line_sprintf(text, "%s: %i left", actives[i].label, actives[i].charges);
		else
			gfc_line_sprintf(text, "%s %is", actives[i].label, (int)ceilf(actives[i].timeLeft));
		gf2d_font_draw_line_tag(text, FT_H1, GFC_COLOR_WHITE, gfc_vector2d(POWERUP_HUD_X, POWERUP_HUD_Y + POWERUP_HUD_LINE_HEIGHT * line));
		line++;
	}
}

void powerup_reset()
{
	memset(actives, 0, sizeof(actives));
	rollTimer = POWERUP_ROLL_EVERY;
}

float powerup_get_value(const char* name)
{
	Powerup* power;
	if (!name) return 0;
	power = powerup_find(name);
	if (!power) return 0;
	return power->value;
}

int powerup_use_charge(const char* name)
{
	Powerup* power;
	if (!name) return 0;
	power = powerup_find(name);
	if ((!power) || (power->charges <= 0)) return 0;

	power->charges--;
	if (power->charges <= 0)
	{
		slog("%s used up", power->name);
		power->active = 0;
	}
	return 1;
}

static Powerup* powerup_find(const char* name)
{
	for (int i = 0; i < MAX_POWERUPS; i++)
	{
		if (!actives[i].active) continue;
		if (gfc_line_cmp(actives[i].name, name) == 0) 
			return &actives[i];
	}
	return NULL;
}

static Powerup* powerup_free_slot()
{
	for (int i = 0; i < MAX_POWERUPS; i++)
	{
		if (!actives[i].active) 
			return &actives[i];
	}
	return NULL;
}

static void powerup_spawn_random()
{
	Entity* item;
	int pick = gfc_random_int(POWERUP_COUNT);

	item = station_spawn_powerup(powerupTypes[pick]);
	if (!item) return;       //every counter was full, try again next roll
	slog("powerup: %s spawned", powerupTypes[pick]);
}
