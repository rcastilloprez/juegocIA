#ifndef ENEMY_MODELS_H
#define ENEMY_MODELS_H

#include "gl_engine.h"

void draw_sphere_smooth(float radius, int segments);
void draw_cylinder(float radius, float height, int segments);
void draw_cube_detailed(float size);
void draw_enemy_model(Enemy *e, int type, float anim);

#endif
