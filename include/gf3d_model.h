#ifndef __GF3D_MODEL_H__
#define __GF3D_MODEL_H__

#include "gf3d_mesh.h"

#define MAX_LIGHTS 16

typedef struct
{
	GFC_Matrix4     model;
	GFC_Matrix4     view;
	GFC_Matrix4     proj;
	GFC_Vector4D    color;
	GFC_Vector4D    ambientLighting;
	GFC_Vector4D    lightPosition[MAX_LIGHTS];
	GFC_Vector4D    lightColor[MAX_LIGHTS];
	float			lightCount;
	GFC_Vector3D	padding;
	GFC_Vector4D	padding2;
}ModelUBO;

typedef struct
{
	int _refCount;
	Mesh *mesh;
	Texture* texture;
	GFC_TextLine filename;
}Model;

/**
* @brief initalizes the model system and mesh subsystem 
* @param modelCount how many concurrent models will be supported by the system 
**/
void model_init_system(Uint32 modelCount); 

void model_free(Model* model);

Model* model_load(const char* filename);

Pipeline* model_get_pipeline();

void gf3d_model_queue_render(Model* model, GFC_Matrix4 mat, GFC_Color colorMod);

void gf3d_add_point_light(GFC_Vector3D position, float radius, GFC_Color color, float brightness);

void gf3d_light_clear();

#endif