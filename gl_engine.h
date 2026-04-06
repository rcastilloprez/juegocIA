#ifndef GL_ENGINE_H
#define GL_ENGINE_H

#include <GL/gl.h>
#include <GL/glx.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <sys/time.h>

#define WINDOW_WIDTH 1366
#define WINDOW_HEIGHT 768
#define MAP_SIZE 32
#define MAX_ENEMIES 30
#define MAX_ACTIVE_ENEMIES 3
#define MAX_PARTICLES 1000
#define MAX_PROJECTILES 100
#define MAX_ITEMS 20

typedef struct {
    float x, y, z;
} Vec3;

typedef struct {
    float x, y, z, w;
} Vec4;

typedef struct {
    Vec3 position;
    Vec3 velocity;
    Vec4 color;
    float life;
    float size;
} Particle;

typedef struct {
    Vec3 position;
    Vec3 velocity;
    float damage;
    int active;
    int owner; /* 0: player, 1: enemy */
    float ttl;
    Vec4 color;
} Projectile;

typedef struct {
    Vec3 position;
    float rotation;
    int health;
    int max_health;
    float speed;
    int active;
    Vec3 color;
    float animation_time;
    int enemy_type;
    float scale;
    float attack_cooldown;
    int elite;
} Enemy;

typedef struct {
    Vec3 position;
    int item_type;
    int active;
    float rotation;
    float bob_offset;
} Item;

typedef struct {
    Vec3 position;
    Vec3 front;
    Vec3 up;
    Vec3 right;
    float yaw;
    float pitch;
    float speed;
    int health;
    int max_health;
    int score;
    int ammo;
    float shoot_cooldown;
    float head_bob;
} Player;

typedef struct {
    Display *display;
    Window window;
    GLXContext glc;
    int running;
    
    int map[MAP_SIZE][MAP_SIZE];
    float wall_height[MAP_SIZE][MAP_SIZE];
    Player player;
    Enemy enemies[MAX_ENEMIES];
    Particle particles[MAX_PARTICLES];
    Projectile projectiles[MAX_PROJECTILES];
    Item items[MAX_ITEMS];
    
    int keys[256];
    int mouse_x, mouse_y;
    int mouse_grabbed;
    
    double delta_time;
    double last_frame_time;
    double fps_accumulator;
    int fps_frames;
    float fps;
    int wave;
    float wave_transition;
    int total_kills;
    float damage_flash;
    int enemies_alive;
    float wave_banner;
    float damage_dir_front;
    float damage_dir_back;
    float damage_dir_left;
    float damage_dir_right;
    
    GLuint wall_texture;
    GLuint floor_texture;
    GLuint ceiling_texture;
} GameEngine;

// Engine initialization
int engine_init(GameEngine *engine);
void engine_cleanup(GameEngine *engine);
void engine_run(GameEngine *engine);

// Menu
void render_menu_3d(GameEngine *engine, float menu_time);
int show_3d_menu(Display *display);

// Rendering
void render_frame(GameEngine *engine);
void render_walls(GameEngine *engine);
void render_floor_ceiling(GameEngine *engine);
void render_enemies(GameEngine *engine);
void render_items(GameEngine *engine);
void render_weapon_model(GameEngine *engine);
void render_particles(GameEngine *engine);
void render_projectiles(GameEngine *engine);
void render_hud(GameEngine *engine);
void render_minimap(GameEngine *engine);

// Game logic
void update_game(GameEngine *engine);
void update_player(GameEngine *engine);
void update_enemies(GameEngine *engine);
void update_items(GameEngine *engine);
void check_item_pickup(GameEngine *engine);
void update_particles(GameEngine *engine);
void update_projectiles(GameEngine *engine);
void handle_input(GameEngine *engine);
void player_shoot(GameEngine *engine);
void spawn_particle(GameEngine *engine, Vec3 pos, Vec3 vel, Vec4 color, float size, float life);
void check_collisions(GameEngine *engine);

// Map generation
void generate_map(GameEngine *engine);

// Math utilities
Vec3 vec3_add(Vec3 a, Vec3 b);
Vec3 vec3_sub(Vec3 a, Vec3 b);
Vec3 vec3_mul(Vec3 v, float s);
Vec3 vec3_normalize(Vec3 v);
float vec3_length(Vec3 v);
float vec3_dot(Vec3 a, Vec3 b);
Vec3 vec3_cross(Vec3 a, Vec3 b);

// Texture generation
GLuint generate_procedural_texture(int width, int height, int type);

// 3D model rendering
void draw_enemy_model(Enemy *e, int type, float animation);
void draw_cube_detailed(float size);
void draw_sphere_smooth(float radius, int segments);
void draw_cylinder(float radius, float height, int segments);

#endif
