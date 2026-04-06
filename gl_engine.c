#include "gl_engine.h"
#include <unistd.h>
#include "enemy_models.h"

#define M_PI 3.14159265358979323846

// ============ MATH UTILITIES ============

Vec3 vec3_add(Vec3 a, Vec3 b) {
    return (Vec3){a.x + b.x, a.y + b.y, a.z + b.z};
}

Vec3 vec3_sub(Vec3 a, Vec3 b) {
    return (Vec3){a.x - b.x, a.y - b.y, a.z - b.z};
}

Vec3 vec3_mul(Vec3 v, float s) {
    return (Vec3){v.x * s, v.y * s, v.z * s};
}

float vec3_length(Vec3 v) {
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

Vec3 vec3_normalize(Vec3 v) {
    float len = vec3_length(v);
    if (len > 0.0f) {
        return vec3_mul(v, 1.0f / len);
    }
    return v;
}

float vec3_dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 vec3_cross(Vec3 a, Vec3 b) {
    return (Vec3){
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

// ============ PROCEDURAL TEXTURE GENERATION ============

GLuint generate_procedural_texture(int width, int height, int type) {
    unsigned char *data = (unsigned char*)malloc(width * height * 4);
    
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int idx = (y * width + x) * 4;
            
            switch(type) {
                case 0: // Stone wall
                {
                    int noise = (rand() % 30) - 15;
                    int base = 100 + noise;
                    int pattern = ((x/4) ^ (y/4)) & 1 ? 10 : -10;
                    data[idx] = base + pattern;
                    data[idx+1] = base + pattern;
                    data[idx+2] = base + pattern + 20;
                    data[idx+3] = 255;
                    break;
                }
                case 1: // Brick wall - MEJORADO
                {
                    int brickX = x % 32;
                    int brickY = y % 16;
                    int offsetX = (y / 16) % 2 ? 16 : 0;
                    brickX = (brickX + offsetX) % 32;
                    
                    if (brickX < 2 || brickY < 2 || brickX > 29 || brickY > 13) {
                        // Cemento entre ladrillos
                        int noise = (rand() % 10) - 5;
                        data[idx] = 90 + noise;
                        data[idx+1] = 90 + noise;
                        data[idx+2] = 95 + noise;
                    } else {
                        // Ladrillo con variación de color
                        int noise = (rand() % 30) - 15;
                        int shadow = (brickX > 20 || brickY > 10) ? -20 : 0;
                        data[idx] = 180 + noise + shadow;
                        data[idx+1] = 70 + noise/2 + shadow;
                        data[idx+2] = 50 + noise/2 + shadow;
                    }
                    data[idx+3] = 255;
                    break;
                }
                case 2: // Metal
                {
                    int pattern = ((x/2) + (y/2)) % 16;
                    int base = 120 + pattern * 3;
                    data[idx] = base;
                    data[idx+1] = base;
                    data[idx+2] = base + 20;
                    data[idx+3] = 255;
                    break;
                }
                case 3: // Floor (stone tiles)
                {
                    int tileX = x % 32;
                    int tileY = y % 32;
                    int noise = (rand() % 15) - 7;
                    int base = 70 + noise;
                    
                    if (tileX < 2 || tileY < 2 || tileX > 29 || tileY > 29) {
                        base = 50;
                    }
                    
                    data[idx] = base;
                    data[idx+1] = base + 5;
                    data[idx+2] = base + 10;
                    data[idx+3] = 255;
                    break;
                }
                case 4: // Ceiling
                {
                    int noise = (rand() % 10) - 5;
                    int base = 40 + noise;
                    data[idx] = base;
                    data[idx+1] = base;
                    data[idx+2] = base + 10;
                    data[idx+3] = 255;
                    break;
                }
                default:
                    data[idx] = 255;
                    data[idx+1] = 255;
                    data[idx+2] = 255;
                    data[idx+3] = 255;
            }
        }
    }
    
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    
    free(data);
    return texture;
}

// ============ MAP GENERATION ============

void generate_map(GameEngine *engine) {
    // Initialize with walls
    for (int y = 0; y < MAP_SIZE; y++) {
        for (int x = 0; x < MAP_SIZE; x++) {
            if (x == 0 || y == 0 || x == MAP_SIZE-1 || y == MAP_SIZE-1) {
                engine->map[y][x] = 1;
                engine->wall_height[y][x] = 2.8f;
            } else {
                engine->map[y][x] = 0;
                engine->wall_height[y][x] = 0.0f;
            }
        }
    }
    
    // Generate maze using recursive division
    for (int i = 0; i < 15; i++) {
        int x = 2 + rand() % (MAP_SIZE - 4);
        int y = 2 + rand() % (MAP_SIZE - 4);
        int length = 3 + rand() % 6;
        int horizontal = rand() % 2;
        
        for (int j = 0; j < length && x < MAP_SIZE-1 && y < MAP_SIZE-1; j++) {
            engine->map[y][x] = rand() % 3 + 1;
            engine->wall_height[y][x] = 1.8f + (rand() % 140) / 100.0f;
            if (horizontal) x++;
            else y++;
        }
    }
    
    // Create rooms
    for (int i = 0; i < 8; i++) {
        int roomX = 3 + rand() % (MAP_SIZE - 10);
        int roomY = 3 + rand() % (MAP_SIZE - 10);
        int roomW = 3 + rand() % 4;
        int roomH = 3 + rand() % 4;
        
        for (int y = roomY; y < roomY + roomH && y < MAP_SIZE-1; y++) {
            for (int x = roomX; x < roomX + roomW && x < MAP_SIZE-1; x++) {
                engine->map[y][x] = 0;
                engine->wall_height[y][x] = 0.0f;
            }
        }
    }
    
    // Ensure starting area is clear
    for (int y = 1; y < 4; y++) {
        for (int x = 1; x < 4; x++) {
            engine->map[y][x] = 0;
            engine->wall_height[y][x] = 0.0f;
        }
    }
}

// ============ ENGINE INITIALIZATION ============

int engine_init(GameEngine *engine) {
    srand(time(NULL));
    
    engine->display = XOpenDisplay(NULL);
    if (!engine->display) {
        fprintf(stderr, "Failed to open X display\n");
        return 0;
    }
    
    static int visual_attribs[] = {
        GLX_RGBA,
        GLX_DEPTH_SIZE, 24,
        GLX_DOUBLEBUFFER,
        None
    };
    
    XVisualInfo *vi = glXChooseVisual(engine->display, 0, visual_attribs);
    if (!vi) {
        fprintf(stderr, "Failed to choose visual\n");
        return 0;
    }
    
    Colormap cmap = XCreateColormap(engine->display, 
                                     RootWindow(engine->display, vi->screen),
                                     vi->visual, AllocNone);
    
    XSetWindowAttributes swa;
    swa.colormap = cmap;
    swa.event_mask = ExposureMask | KeyPressMask | KeyReleaseMask | 
                     PointerMotionMask | ButtonPressMask | ButtonReleaseMask;
    
    engine->window = XCreateWindow(engine->display, 
                                    RootWindow(engine->display, vi->screen),
                                    0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, 0,
                                    vi->depth, InputOutput, vi->visual,
                                    CWColormap | CWEventMask, &swa);
    
    XStoreName(engine->display, engine->window, "DUNGEON QUEST 3D - OpenGL Edition");
    XMapWindow(engine->display, engine->window);
    
    engine->glc = glXCreateContext(engine->display, vi, NULL, GL_TRUE);
    glXMakeCurrent(engine->display, engine->window, engine->glc);
    
    // Grab mouse
    XGrabPointer(engine->display, engine->window, True,
                 PointerMotionMask | ButtonPressMask | ButtonReleaseMask,
                 GrabModeAsync, GrabModeAsync, engine->window, None, CurrentTime);
    
    // Hide cursor
    Cursor invisibleCursor;
    Pixmap bitmapNoData;
    XColor black;
    static char noData[] = { 0,0,0,0,0,0,0,0 };
    black.red = black.green = black.blue = 0;
    bitmapNoData = XCreateBitmapFromData(engine->display, engine->window, noData, 8, 8);
    invisibleCursor = XCreatePixmapCursor(engine->display, bitmapNoData, bitmapNoData, 
                                          &black, &black, 0, 0);
    XDefineCursor(engine->display, engine->window, invisibleCursor);
    XFreeCursor(engine->display, invisibleCursor);
    XFreePixmap(engine->display, bitmapNoData);
    
    // OpenGL setup
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
    
    // Set up lighting - MEJORADO con múltiples luces
    GLfloat light0_position[] = {0.0f, 15.0f, 0.0f, 1.0f};
    GLfloat light0_ambient[] = {0.2f, 0.2f, 0.3f, 1.0f};
    GLfloat light0_diffuse[] = {0.7f, 0.7f, 0.8f, 1.0f};
    GLfloat light0_specular[] = {1.0f, 1.0f, 1.0f, 1.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, light0_position);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light0_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light0_specular);
    
    // Luz adicional más cálida
    glEnable(GL_LIGHT1);
    GLfloat light1_position[] = {MAP_SIZE/2.0f, 5.0f, MAP_SIZE/2.0f, 1.0f};
    GLfloat light1_ambient[] = {0.1f, 0.05f, 0.0f, 1.0f};
    GLfloat light1_diffuse[] = {0.9f, 0.6f, 0.3f, 1.0f};
    glLightfv(GL_LIGHT1, GL_POSITION, light1_position);
    glLightfv(GL_LIGHT1, GL_AMBIENT, light1_ambient);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, light1_diffuse);
    glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.05f);
    glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.005f);
    
    // Propiedades del material
    GLfloat mat_specular[] = {0.5f, 0.5f, 0.5f, 1.0f};
    GLfloat mat_shininess[] = {32.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, mat_specular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, mat_shininess);
    
    // Generate textures
    engine->wall_texture = generate_procedural_texture(128, 128, 1);
    engine->floor_texture = generate_procedural_texture(128, 128, 3);
    engine->ceiling_texture = generate_procedural_texture(128, 128, 4);
    
    // Initialize game state
    generate_map(engine);
    
    // Initialize player
    engine->player.position = (Vec3){2.5f, 0.5f, 2.5f};
    engine->player.front = (Vec3){1.0f, 0.0f, 0.0f};
    engine->player.up = (Vec3){0.0f, 1.0f, 0.0f};
    engine->player.yaw = 0.0f;
    engine->player.pitch = 0.0f;
    engine->player.speed = 5.0f;
    engine->player.health = 100;
    engine->player.max_health = 100;
    engine->player.score = 0;
    engine->player.ammo = 160;
    engine->player.shoot_cooldown = 0.0f;
    engine->player.head_bob = 0.0f;
    engine->wave = 1;
    engine->wave_transition = 0.0f;
    engine->total_kills = 0;
    engine->damage_flash = 0.0f;
    engine->enemies_alive = 0;
    engine->wave_banner = 2.2f;
    engine->damage_dir_front = 0.0f;
    engine->damage_dir_back = 0.0f;
    engine->damage_dir_left = 0.0f;
    engine->damage_dir_right = 0.0f;
    
    // Initialize enemies
    for (int i = 0; i < MAX_ENEMIES; i++) {
        int x, y;
        do {
            x = 1 + rand() % (MAP_SIZE - 2);
            y = 1 + rand() % (MAP_SIZE - 2);
        } while (engine->map[y][x] != 0 || (x < 5 && y < 5));
        
        engine->enemies[i].position = (Vec3){x + 0.5f, 0.5f, y + 0.5f};
        engine->enemies[i].rotation = (rand() % 360) * M_PI / 180.0f;
        engine->enemies[i].enemy_type = rand() % 3;
        engine->enemies[i].scale = 0.8f + (rand() % 40) / 100.0f;
        engine->enemies[i].health = 45 + rand() % 35;
        engine->enemies[i].max_health = engine->enemies[i].health;
        engine->enemies[i].speed = 1.3f + (rand() % 90) / 100.0f;
        engine->enemies[i].active = (i < MAX_ACTIVE_ENEMIES) ? 1 : 0;
        engine->enemies[i].attack_cooldown = 0.0f;
        engine->enemies[i].elite = 0;
        
        float hue = (rand() % 360) / 360.0f;
        engine->enemies[i].color = (Vec3){
            0.5f + 0.5f * sinf(hue * 6.28f),
            0.5f + 0.5f * sinf(hue * 6.28f + 2.09f),
            0.5f + 0.5f * sinf(hue * 6.28f + 4.18f)
        };
        engine->enemies[i].animation_time = 0.0f;
    }
    
    // Initialize items
    for (int i = 0; i < MAX_ITEMS; i++) {
        int x, y;
        do {
            x = 2 + rand() % (MAP_SIZE - 4);
            y = 2 + rand() % (MAP_SIZE - 4);
        } while (engine->map[y][x] != 0);
        engine->items[i].active = 1;
        engine->items[i].position = (Vec3){x + 0.5f, 0.3f, y + 0.5f};
        engine->items[i].item_type = i % 3;
        engine->items[i].rotation = (float)(rand() % 360);
        engine->items[i].bob_offset = ((float)(rand() % 100) / 100.0f) * 6.28f;
    }
    
    // Initialize particles and projectiles
    for (int i = 0; i < MAX_PARTICLES; i++) {
        engine->particles[i].life = 0.0f;
    }
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        engine->projectiles[i].active = 0;
        engine->projectiles[i].owner = 0;
        engine->projectiles[i].ttl = 0.0f;
        engine->projectiles[i].color = (Vec4){1.0f, 1.0f, 0.3f, 1.0f};
    }
    
    memset(engine->keys, 0, sizeof(engine->keys));
    engine->running = 1;
    engine->mouse_x = WINDOW_WIDTH / 2;
    engine->mouse_y = WINDOW_HEIGHT / 2;
    engine->mouse_grabbed = 1;
    
    struct timeval tv;
    gettimeofday(&tv, NULL);
    engine->last_frame_time = tv.tv_sec + tv.tv_usec / 1000000.0;
    engine->fps_accumulator = 0.0;
    engine->fps_frames = 0;
    engine->fps = 0.0f;
    
    return 1;
}

void engine_cleanup(GameEngine *engine) {
    glDeleteTextures(1, &engine->wall_texture);
    glDeleteTextures(1, &engine->floor_texture);
    glDeleteTextures(1, &engine->ceiling_texture);
    
    glXMakeCurrent(engine->display, None, NULL);
    glXDestroyContext(engine->display, engine->glc);
    XDestroyWindow(engine->display, engine->window);
    XCloseDisplay(engine->display);
}

// ============ PARTICLE SYSTEM ============

void spawn_particle(GameEngine *engine, Vec3 pos, Vec3 vel, Vec4 color, float size, float life) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (engine->particles[i].life <= 0.0f) {
            engine->particles[i].position = pos;
            engine->particles[i].velocity = vel;
            engine->particles[i].color = color;
            engine->particles[i].size = size;
            engine->particles[i].life = life;
            break;
        }
    }
}

void update_particles(GameEngine *engine) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (engine->particles[i].life > 0.0f) {
            engine->particles[i].life -= engine->delta_time;
            engine->particles[i].position = vec3_add(engine->particles[i].position,
                                                     vec3_mul(engine->particles[i].velocity, engine->delta_time));
            engine->particles[i].velocity.y -= 2.0f * engine->delta_time; // Gravity
        }
    }
}

// ============ PLAYER ============

void update_player(GameEngine *engine) {
    Player *p = &engine->player;
    
    // Update direction vectors
    p->front.x = cosf(p->pitch) * cosf(p->yaw);
    p->front.y = sinf(p->pitch);
    p->front.z = cosf(p->pitch) * sinf(p->yaw);
    p->front = vec3_normalize(p->front);
    
    p->right = vec3_normalize(vec3_cross(p->front, (Vec3){0.0f, 1.0f, 0.0f}));
    p->up = vec3_normalize(vec3_cross(p->right, p->front));
    
    // Movement
    Vec3 move = {0, 0, 0};
    float speed = p->speed * engine->delta_time;
    
    if (engine->keys['w']) {
        Vec3 forward = {p->front.x, 0, p->front.z};
        forward = vec3_normalize(forward);
        move = vec3_add(move, vec3_mul(forward, speed));
    }
    if (engine->keys['s']) {
        Vec3 forward = {p->front.x, 0, p->front.z};
        forward = vec3_normalize(forward);
        move = vec3_sub(move, vec3_mul(forward, speed));
    }
    if (engine->keys['a']) {
        move = vec3_sub(move, vec3_mul(p->right, speed));
    }
    if (engine->keys['d']) {
        move = vec3_add(move, vec3_mul(p->right, speed));
    }
    
    // Collision detection
    Vec3 newPos = vec3_add(p->position, move);
    int mapX = (int)newPos.x;
    int mapZ = (int)newPos.z;
    
    if (mapX >= 0 && mapX < MAP_SIZE && mapZ >= 0 && mapZ < MAP_SIZE) {
        if (engine->map[mapZ][mapX] == 0) {
            p->position = newPos;
        }
    }

    if (fabsf(move.x) > 0.0001f || fabsf(move.z) > 0.0001f) {
        p->head_bob += 8.0f * engine->delta_time;
    }
    
    // Shoot cooldown
    if (p->shoot_cooldown > 0.0f) {
        p->shoot_cooldown -= engine->delta_time;
    }
}

void player_shoot(GameEngine *engine) {
    if (engine->player.shoot_cooldown > 0.0f || engine->player.ammo <= 0) return;
    
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (!engine->projectiles[i].active) {
            engine->projectiles[i].position = vec3_add(engine->player.position,
                                                       vec3_mul(engine->player.front, 0.5f));
            engine->projectiles[i].velocity = vec3_mul(engine->player.front, 15.0f);
            engine->projectiles[i].damage = 25.0f;
            engine->projectiles[i].active = 1;
            engine->projectiles[i].owner = 0;
            engine->projectiles[i].ttl = 2.2f;
            engine->projectiles[i].color = (Vec4){1.0f, 0.92f, 0.35f, 1.0f};
            engine->player.shoot_cooldown = 0.3f;
            engine->player.ammo--;
            
            // Muzzle flash particles (optimized)
            for (int j = 0; j < 6; j++) {
                Vec3 particleVel = {
                    engine->player.front.x + (rand() % 100 - 50) / 50.0f,
                    engine->player.front.y + (rand() % 100 - 50) / 50.0f,
                    engine->player.front.z + (rand() % 100 - 50) / 50.0f
                };
                spawn_particle(engine, engine->projectiles[i].position, particleVel,
                             (Vec4){1.0f, 0.8f, 0.2f, 1.0f}, 0.1f, 0.2f);
            }
            break;
        }
    }
}

// ============ PROJECTILES ============

void update_projectiles(GameEngine *engine) {
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (engine->projectiles[i].active) {
            Projectile *proj = &engine->projectiles[i];
            proj->ttl -= engine->delta_time;
            
            proj->position = vec3_add(proj->position, 
                                     vec3_mul(proj->velocity, engine->delta_time));
            
            // Check wall collision
            int mapX = (int)proj->position.x;
            int mapZ = (int)proj->position.z;
            
            if (proj->ttl <= 0.0f || mapX < 0 || mapX >= MAP_SIZE || mapZ < 0 || mapZ >= MAP_SIZE ||
                engine->map[mapZ][mapX] != 0) {
                proj->active = 0;
                
                // Impact particles (optimized)
                for (int j = 0; j < 8; j++) {
                    Vec3 particleVel = {
                        (rand() % 100 - 50) / 25.0f,
                        (rand() % 100 - 50) / 25.0f,
                        (rand() % 100 - 50) / 25.0f
                    };
                    spawn_particle(engine, proj->position, particleVel,
                                 (Vec4){0.8f, 0.8f, 0.2f, 1.0f}, 0.08f, 0.5f);
                }
            }
        }
    }
}

// ============ ENEMIES ============

void update_enemies(GameEngine *engine) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!engine->enemies[i].active) continue;
        
        Enemy *e = &engine->enemies[i];
        e->animation_time += engine->delta_time;
        
        // Simple AI - move towards player
        Vec3 toPlayer = vec3_sub(engine->player.position, e->position);
        float distance = vec3_length(toPlayer);
        
        if (distance > 1.0f && distance < 15.0f) {
            toPlayer = vec3_normalize(toPlayer);
            Vec3 orbit = {-toPlayer.z, 0.0f, toPlayer.x};
            float orbiting = e->enemy_type == 2 ? 0.45f : (e->enemy_type == 1 ? 0.30f : 0.10f);
            Vec3 dir = vec3_normalize(vec3_add(toPlayer, vec3_mul(orbit, orbiting)));
            float rush = (e->enemy_type == 0 && distance < 6.0f) ? 1.28f : 1.0f;
            Vec3 move = vec3_mul(dir, e->speed * rush * engine->delta_time);
            
            Vec3 newPos = vec3_add(e->position, move);
            int mapX = (int)newPos.x;
            int mapZ = (int)newPos.z;
            
            if (mapX >= 0 && mapX < MAP_SIZE && mapZ >= 0 && mapZ < MAP_SIZE &&
                engine->map[mapZ][mapX] == 0) {
                e->position = newPos;
            }
            
            e->rotation = atan2f(dir.z, dir.x);
        }
        
        if (e->attack_cooldown > 0.0f) {
            e->attack_cooldown -= engine->delta_time;
        }

        // Ranged attacks by archetype
        if (distance < 11.0f && distance > 2.8f && e->attack_cooldown <= 0.0f && e->enemy_type != 0) {
            for (int p = 0; p < MAX_PROJECTILES; p++) {
                if (engine->projectiles[p].active) continue;
                Vec3 dir = vec3_normalize(vec3_sub(engine->player.position, e->position));
                engine->projectiles[p].active = 1;
                engine->projectiles[p].owner = 1;
                engine->projectiles[p].position = vec3_add(e->position, (Vec3){0.0f, 0.2f, 0.0f});
                float speed = e->enemy_type == 1 ? 9.0f : 7.2f;
                engine->projectiles[p].velocity = vec3_mul(dir, speed);
                engine->projectiles[p].damage = e->enemy_type == 1 ? 8.0f : 14.0f;
                engine->projectiles[p].ttl = 3.0f;
                engine->projectiles[p].color = e->enemy_type == 1 ? (Vec4){0.3f, 0.95f, 1.0f, 1.0f}
                                                                   : (Vec4){1.0f, 0.35f, 0.2f, 1.0f};
                e->attack_cooldown = e->enemy_type == 1 ? 1.05f : 1.45f;

                for (int k = 0; k < 6; k++) {
                    Vec3 v = {(rand() % 100 - 50) / 70.0f, (rand() % 100 - 50) / 70.0f, (rand() % 100 - 50) / 70.0f};
                    spawn_particle(engine, engine->projectiles[p].position, v, engine->projectiles[p].color, 0.06f, 0.35f);
                }
                break;
            }
        }

        // Damage player on contact
        if (distance < 0.9f && e->attack_cooldown <= 0.0f) {
            int dmg = 6 + e->enemy_type * 3;
            if (e->elite) dmg += 4;
            engine->player.health -= dmg;
            if (engine->player.health < 0) engine->player.health = 0;
            engine->damage_flash = 0.6f;
            e->attack_cooldown = 0.6f;

            Vec3 toP = vec3_normalize(vec3_sub(engine->player.position, e->position));
            float f = vec3_dot(toP, engine->player.front);
            float s = vec3_dot(toP, engine->player.right);
            if (fabsf(f) > fabsf(s)) {
                if (f > 0.0f) engine->damage_dir_front = 1.0f;
                else engine->damage_dir_back = 1.0f;
            } else {
                if (s > 0.0f) engine->damage_dir_right = 1.0f;
                else engine->damage_dir_left = 1.0f;
            }
        }
    }
}

void update_items(GameEngine *engine) {
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (!engine->items[i].active) continue;
        engine->items[i].rotation += 100.0f * engine->delta_time;
        if (engine->items[i].rotation > 360.0f) engine->items[i].rotation -= 360.0f;
    }
}

void check_item_pickup(GameEngine *engine) {
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (!engine->items[i].active) continue;
        float d = vec3_length(vec3_sub(engine->items[i].position, engine->player.position));
        if (d > 0.9f) continue;

        if (engine->items[i].item_type == 0) {
            engine->player.health += 30;
            if (engine->player.health > engine->player.max_health) {
                engine->player.health = engine->player.max_health;
            }
        } else if (engine->items[i].item_type == 1) {
            engine->player.ammo += 35;
            if (engine->player.ammo > 300) engine->player.ammo = 300;
        } else {
            engine->player.score += 150;
        }

        for (int p = 0; p < 24; p++) {
            Vec3 v = {
                (rand() % 100 - 50) / 35.0f,
                (rand() % 100) / 40.0f,
                (rand() % 100 - 50) / 35.0f
            };
            Vec4 c = engine->items[i].item_type == 0 ? (Vec4){0.2f, 1.0f, 0.2f, 1.0f}
                                                     : engine->items[i].item_type == 1 ? (Vec4){0.2f, 0.6f, 1.0f, 1.0f}
                                                                                       : (Vec4){1.0f, 0.8f, 0.2f, 1.0f};
            spawn_particle(engine, engine->items[i].position, v, c, 0.08f, 0.7f);
        }
        engine->items[i].active = 0;
    }
}

void check_collisions(GameEngine *engine) {
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (!engine->projectiles[i].active) continue;

        if (engine->projectiles[i].owner == 1) {
            float pd = vec3_length(vec3_sub(engine->projectiles[i].position, engine->player.position));
            if (pd < 0.55f) {
                engine->player.health -= (int)engine->projectiles[i].damage;
                if (engine->player.health < 0) engine->player.health = 0;
                engine->damage_flash = 0.8f;
                Vec3 origin = vec3_sub(engine->projectiles[i].position, engine->player.position);
                origin = vec3_normalize(origin);
                float f = vec3_dot(origin, engine->player.front);
                float s = vec3_dot(origin, engine->player.right);
                if (fabsf(f) > fabsf(s)) {
                    if (f > 0.0f) engine->damage_dir_front = 1.0f;
                    else engine->damage_dir_back = 1.0f;
                } else {
                    if (s > 0.0f) engine->damage_dir_right = 1.0f;
                    else engine->damage_dir_left = 1.0f;
                }
                engine->projectiles[i].active = 0;
                for (int k = 0; k < 15; k++) {
                    Vec3 v = {(rand() % 100 - 50) / 30.0f, (rand() % 100 - 50) / 30.0f, (rand() % 100 - 50) / 30.0f};
                    spawn_particle(engine, engine->player.position, v, (Vec4){1.0f, 0.2f, 0.2f, 1.0f}, 0.08f, 0.45f);
                }
            }
            continue;
        }
        
        for (int j = 0; j < MAX_ENEMIES; j++) {
            if (!engine->enemies[j].active) continue;
            
            Vec3 diff = vec3_sub(engine->projectiles[i].position, engine->enemies[j].position);
            float distance = vec3_length(diff);
            
            if (distance < 0.5f) {
                engine->enemies[j].health -= engine->projectiles[i].damage;
                engine->projectiles[i].active = 0;
                
                // Blood particles (optimized)
                for (int k = 0; k < 10; k++) {
                    Vec3 particleVel = {
                        (rand() % 100 - 50) / 20.0f,
                        (rand() % 100 - 50) / 20.0f,
                        (rand() % 100 - 50) / 20.0f
                    };
                    spawn_particle(engine, engine->enemies[j].position, particleVel,
                                 (Vec4){0.8f, 0.1f, 0.1f, 1.0f}, 0.1f, 1.0f);
                }
                
                if (engine->enemies[j].health <= 0) {
                    engine->enemies[j].active = 0;
                    engine->player.score += engine->enemies[j].elite ? 220 : 100;
                    engine->total_kills++;
                    
                    // Death explosion (optimized)
                    for (int k = 0; k < 22; k++) {
                        Vec3 particleVel = {
                            (rand() % 100 - 50) / 15.0f,
                            (rand() % 100 - 50) / 15.0f + 2.0f,
                            (rand() % 100 - 50) / 15.0f
                        };
                        spawn_particle(engine, engine->enemies[j].position, particleVel,
                                     (Vec4){engine->enemies[j].color.x, 
                                            engine->enemies[j].color.y, 
                                            engine->enemies[j].color.z, 1.0f}, 
                                     0.12f, 1.5f);
                    }
                }
                
                break;
            }
        }
    }
}

void update_game(GameEngine *engine) {
    update_player(engine);
    update_enemies(engine);
    update_items(engine);
    update_projectiles(engine);
    update_particles(engine);
    check_item_pickup(engine);
    check_collisions(engine);

    if (engine->damage_flash > 0.0f) {
        engine->damage_flash -= engine->delta_time * 1.8f;
        if (engine->damage_flash < 0.0f) engine->damage_flash = 0.0f;
    }
    engine->damage_dir_front = fmaxf(0.0f, engine->damage_dir_front - (float)(engine->delta_time * 1.8f));
    engine->damage_dir_back  = fmaxf(0.0f, engine->damage_dir_back  - (float)(engine->delta_time * 1.8f));
    engine->damage_dir_left  = fmaxf(0.0f, engine->damage_dir_left  - (float)(engine->delta_time * 1.8f));
    engine->damage_dir_right = fmaxf(0.0f, engine->damage_dir_right - (float)(engine->delta_time * 1.8f));
    if (engine->wave_banner > 0.0f) engine->wave_banner -= (float)engine->delta_time;

    int alive = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (engine->enemies[i].active) alive++;
    }
    engine->enemies_alive = alive;
    if (alive == 0) {
        engine->wave_transition += engine->delta_time;
        if (engine->wave_transition > 1.0f) {
            engine->wave++;
            engine->wave_transition = 0.0f;
            engine->wave_banner = 1.8f;
            engine->player.health += 20;
            if (engine->player.health > engine->player.max_health) engine->player.health = engine->player.max_health;
            engine->player.ammo += 40;
            if (engine->player.ammo > 300) engine->player.ammo = 300;
            if (engine->player.health < 45) engine->player.health += 12;
            if (engine->player.ammo < 60) engine->player.ammo += 25;

            for (int i = 0; i < MAX_ENEMIES; i++) {
                int x, y;
                do {
                    x = 1 + rand() % (MAP_SIZE - 2);
                    y = 1 + rand() % (MAP_SIZE - 2);
                } while (engine->map[y][x] != 0 || (x < 5 && y < 5));

                engine->enemies[i].position = (Vec3){x + 0.5f, 0.5f, y + 0.5f};
                engine->enemies[i].rotation = (rand() % 360) * M_PI / 180.0f;
                engine->enemies[i].enemy_type = rand() % 3;
                engine->enemies[i].scale = 0.82f + (rand() % 45) / 100.0f;
                engine->enemies[i].health = 40 + engine->wave * 8 + rand() % 40;
                engine->enemies[i].max_health = engine->enemies[i].health;
                engine->enemies[i].speed = 1.2f + 0.05f * engine->wave + (rand() % 90) / 130.0f;
                engine->enemies[i].active = (i < MAX_ACTIVE_ENEMIES) ? 1 : 0;
                engine->enemies[i].attack_cooldown = (rand() % 100) / 100.0f;
                engine->enemies[i].elite = (engine->wave >= 3 && (rand() % 100) < (8 + engine->wave * 2)) ? 1 : 0;
                if (engine->enemies[i].elite) {
                    engine->enemies[i].health = (int)(engine->enemies[i].health * 1.7f);
                    engine->enemies[i].max_health = engine->enemies[i].health;
                    engine->enemies[i].speed *= 1.15f;
                    engine->enemies[i].scale *= 1.18f;
                }
                float hue = (rand() % 360) / 360.0f;
                engine->enemies[i].color = (Vec3){
                    0.5f + 0.5f * sinf(hue * 6.28f),
                    0.5f + 0.5f * sinf(hue * 6.28f + 2.09f),
                    0.5f + 0.5f * sinf(hue * 6.28f + 4.18f)
                };
                if (engine->enemies[i].elite) {
                    engine->enemies[i].color.x = fminf(1.0f, engine->enemies[i].color.x + 0.3f);
                    engine->enemies[i].color.y = fminf(1.0f, engine->enemies[i].color.y + 0.2f);
                    engine->enemies[i].color.z = fminf(1.0f, engine->enemies[i].color.z + 0.4f);
                }
                engine->enemies[i].animation_time = 0.0f;
            }
        }
    } else {
        engine->wave_transition = 0.0f;
    }
}

// ============ RENDERING ============

void render_floor_ceiling(GameEngine *engine) {
    glDisable(GL_LIGHTING);
    glEnable(GL_FOG);
    
    // Configurar niebla
    GLfloat fogColor[4] = {0.05f, 0.05f, 0.1f, 1.0f};
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogf(GL_FOG_DENSITY, 0.05f);
    glFogi(GL_FOG_MODE, GL_EXP2);
    
    // Floor con gradiente
    glBindTexture(GL_TEXTURE_2D, engine->floor_texture);
    glBegin(GL_QUADS);
    
    for (int z = 0; z < MAP_SIZE; z++) {
        for (int x = 0; x < MAP_SIZE; x++) {
            // Gradiente de color basado en posición
            float distFromCenter = sqrtf((x - MAP_SIZE/2.0f)*(x - MAP_SIZE/2.0f) + 
                                        (z - MAP_SIZE/2.0f)*(z - MAP_SIZE/2.0f));
            float colorMod = 1.0f - (distFromCenter / (MAP_SIZE * 0.7f));
            if (colorMod < 0.3f) colorMod = 0.3f;
            
            float wave = 0.06f * sinf((x + (float)engine->last_frame_time * 1.3f) * 0.8f) *
                         cosf((z + (float)engine->last_frame_time * 1.1f) * 0.7f);
            glColor3f((0.45f + wave) * colorMod, (0.48f + wave) * colorMod, (0.58f + wave) * colorMod);
            glTexCoord2f(0, 0); glVertex3f(x, 0, z);
            glTexCoord2f(1, 0); glVertex3f(x+1, 0, z);
            glTexCoord2f(1, 1); glVertex3f(x+1, 0, z+1);
            glTexCoord2f(0, 1); glVertex3f(x, 0, z+1);
        }
    }
    glEnd();
    
    // Ceiling más oscuro
    glBindTexture(GL_TEXTURE_2D, engine->ceiling_texture);
    glBegin(GL_QUADS);
    glColor3f(0.16f, 0.18f, 0.24f);
    for (int z = 0; z < MAP_SIZE; z++) {
        for (int x = 0; x < MAP_SIZE; x++) {
            float roof = 2.0f + 0.06f * sinf((x + z) * 0.7f);
            glTexCoord2f(0, 0); glVertex3f(x, roof, z);
            glTexCoord2f(1, 0); glVertex3f(x+1, roof, z);
            glTexCoord2f(1, 1); glVertex3f(x+1, roof, z+1);
            glTexCoord2f(0, 1); glVertex3f(x, roof, z+1);
        }
    }
    glEnd();
    
    glDisable(GL_FOG);
    glEnable(GL_LIGHTING);
}

void render_walls(GameEngine *engine) {
    glBindTexture(GL_TEXTURE_2D, engine->wall_texture);
    glColor3f(1.0f, 1.0f, 1.0f);
    
    for (int z = 0; z < MAP_SIZE; z++) {
        for (int x = 0; x < MAP_SIZE; x++) {
            if (engine->map[z][x] == 0) continue;
            
            float height = engine->wall_height[z][x] > 0.2f ? engine->wall_height[z][x] : 2.0f;
            float style = 0.8f + 0.2f * sinf((x + z) * 0.8f);
            
            // Draw cube faces
            glBegin(GL_QUADS);
            
            // Front
            if (z == 0 || engine->map[z-1][x] == 0) {
                glNormal3f(0, 0, -1);
                glColor3f(0.75f * style, 0.72f * style, 0.7f * style);
                glTexCoord2f(0, 0); glVertex3f(x, 0, z);
                glTexCoord2f(1, 0); glVertex3f(x+1, 0, z);
                glTexCoord2f(1, 1); glVertex3f(x+1, height, z);
                glTexCoord2f(0, 1); glVertex3f(x, height, z);
            }
            
            // Back
            if (z == MAP_SIZE-1 || engine->map[z+1][x] == 0) {
                glNormal3f(0, 0, 1);
                glColor3f(0.82f * style, 0.78f * style, 0.74f * style);
                glTexCoord2f(0, 0); glVertex3f(x, 0, z+1);
                glTexCoord2f(1, 0); glVertex3f(x+1, 0, z+1);
                glTexCoord2f(1, 1); glVertex3f(x+1, height, z+1);
                glTexCoord2f(0, 1); glVertex3f(x, height, z+1);
            }
            
            // Left
            if (x == 0 || engine->map[z][x-1] == 0) {
                glNormal3f(-1, 0, 0);
                glColor3f(0.65f * style, 0.62f * style, 0.6f * style);
                glTexCoord2f(0, 0); glVertex3f(x, 0, z);
                glTexCoord2f(1, 0); glVertex3f(x, 0, z+1);
                glTexCoord2f(1, 1); glVertex3f(x, height, z+1);
                glTexCoord2f(0, 1); glVertex3f(x, height, z);
            }
            
            // Right
            if (x == MAP_SIZE-1 || engine->map[z][x+1] == 0) {
                glNormal3f(1, 0, 0);
                glColor3f(0.9f * style, 0.86f * style, 0.82f * style);
                glTexCoord2f(0, 0); glVertex3f(x+1, 0, z);
                glTexCoord2f(1, 0); glVertex3f(x+1, 0, z+1);
                glTexCoord2f(1, 1); glVertex3f(x+1, height, z+1);
                glTexCoord2f(0, 1); glVertex3f(x+1, height, z);
            }

            // Top cap
            glNormal3f(0, 1, 0);
            glColor3f(0.55f, 0.52f, 0.5f);
            glTexCoord2f(0, 0); glVertex3f(x, height, z);
            glTexCoord2f(1, 0); glVertex3f(x+1, height, z);
            glTexCoord2f(1, 1); glVertex3f(x+1, height, z+1);
            glTexCoord2f(0, 1); glVertex3f(x, height, z+1);
            
            glEnd();
        }
    }
}

void render_enemies(GameEngine *engine) {
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!engine->enemies[i].active) continue;
        
        Enemy *e = &engine->enemies[i];
        float dist = vec3_length(vec3_sub(e->position, engine->player.position));
        if (dist > 18.0f) continue;
        
        glPushMatrix();
        glTranslatef(e->position.x, e->position.y, e->position.z);
        
        glRotatef(-engine->player.yaw * 180.0f / M_PI + 180, 0, 1, 0);

        // Ground shadow (soft)
        glDisable(GL_LIGHTING);
        glColor4f(0.0f, 0.0f, 0.0f, 0.28f);
        glBegin(GL_QUADS);
        glVertex3f(-0.55f, -0.35f, -0.20f);
        glVertex3f( 0.55f, -0.35f, -0.20f);
        glVertex3f( 0.55f, -0.35f,  0.20f);
        glVertex3f(-0.55f, -0.35f,  0.20f);
        glEnd();
        glEnable(GL_LIGHTING);
        
        draw_enemy_model(e, e->enemy_type, e->animation_time);
        if (e->elite) {
            glDisable(GL_LIGHTING);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glColor4f(0.78f, 0.45f, 1.0f, 0.30f);
            glBegin(GL_QUADS);
            glVertex3f(-0.70f, -0.35f, 0.0f);
            glVertex3f( 0.70f, -0.35f, 0.0f);
            glVertex3f( 0.70f,  1.15f, 0.0f);
            glVertex3f(-0.70f,  1.15f, 0.0f);
            glEnd();
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glEnable(GL_LIGHTING);
        }

        // Additive glow pass
        glDisable(GL_LIGHTING);
        float aura = 0.12f + 0.06f * sinf(e->animation_time * 6.0f);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glColor4f(e->color.x * 1.2f, e->color.y * 1.2f, e->color.z * 1.2f, 0.18f);
        glBegin(GL_QUADS);
        glVertex3f(-0.45f - aura, -0.2f, 0.0f);
        glVertex3f( 0.45f + aura, -0.2f, 0.0f);
        glVertex3f( 0.45f + aura,  0.9f, 0.0f);
        glVertex3f(-0.45f - aura,  0.9f, 0.0f);
        glEnd();
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_LIGHTING);
        
        glDisable(GL_LIGHTING);
        float healthPercent = (float)e->health / (float)e->max_health;
        
        glColor3f(0.0f, 0.0f, 0.0f);
        glBegin(GL_LINE_LOOP);
        glVertex3f(-0.32f, 0.85f, 0);
        glVertex3f(0.32f, 0.85f, 0);
        glVertex3f(0.32f, 0.95f, 0);
        glVertex3f(-0.32f, 0.95f, 0);
        glEnd();
        
        glBegin(GL_QUADS);
        glColor3f(0.6f, 0.0f, 0.0f);
        glVertex3f(-0.3f, 0.87f, 0.01f);
        glVertex3f(0.3f, 0.87f, 0.01f);
        glVertex3f(0.3f, 0.93f, 0.01f);
        glVertex3f(-0.3f, 0.93f, 0.01f);
        
        if (healthPercent > 0.5f) {
            glColor3f((1.0f - healthPercent) * 2.0f, 1.0f, 0.0f);
        } else {
            glColor3f(1.0f, healthPercent * 2.0f, 0.0f);
        }
        glVertex3f(-0.3f, 0.87f, 0.02f);
        glVertex3f(-0.3f + 0.6f * healthPercent, 0.87f, 0.02f);
        glVertex3f(-0.3f + 0.6f * healthPercent, 0.93f, 0.02f);
        glVertex3f(-0.3f, 0.93f, 0.02f);
        glEnd();
        
        glEnable(GL_LIGHTING);
        glPopMatrix();

        // Ambient trail particles
        if ((rand() % 100) < 5) {
            Vec3 p = e->position;
            p.y += 0.15f + (rand() % 100) / 500.0f;
            Vec3 v = {
                (rand() % 100 - 50) / 180.0f,
                (rand() % 100) / 260.0f,
                (rand() % 100 - 50) / 180.0f
            };
            Vec4 c = {e->color.x, e->color.y, e->color.z, 0.85f};
            spawn_particle(engine, p, v, c, 0.05f, 0.55f);
        }

        // Type-specific ambience particles for better silhouette/identity
        if ((rand() % 100) < 3) {
            Vec3 p = e->position;
            Vec3 v = {(rand() % 100 - 50) / 200.0f, (rand() % 100) / 220.0f, (rand() % 100 - 50) / 200.0f};
            Vec4 c;
            if (e->enemy_type == 0) {
                p.y += 0.08f;
                c = (Vec4){1.0f, 0.18f, 0.12f, 0.9f};
            } else if (e->enemy_type == 1) {
                p.y += 0.18f;
                c = (Vec4){0.28f, 1.0f, 1.0f, 0.85f};
            } else {
                p.y += 0.25f;
                c = (Vec4){0.95f, 0.42f, 0.2f, 0.9f};
            }
            spawn_particle(engine, p, v, c, 0.055f, 0.45f);
        }
    }
    
    glEnable(GL_TEXTURE_2D);
}

void render_items(GameEngine *engine) {
    glDisable(GL_TEXTURE_2D);
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (!engine->items[i].active) continue;
        Item *it = &engine->items[i];
        float bob = 0.12f * sinf((float)engine->last_frame_time * 3.0f + it->bob_offset);

        glPushMatrix();
        glTranslatef(it->position.x, it->position.y + bob, it->position.z);
        glRotatef(it->rotation, 0, 1, 0);

        if (it->item_type == 0) {
            glColor3f(0.2f, 1.0f, 0.2f);
            draw_cube_detailed(0.35f);
            glRotatef(90, 0, 1, 0);
            draw_cube_detailed(0.35f);
        } else if (it->item_type == 1) {
            glColor3f(0.2f, 0.7f, 1.0f);
            draw_cylinder(0.14f, 0.45f, 12);
            glTranslatef(0.0f, 0.28f, 0.0f);
            draw_sphere_smooth(0.12f, 8);
        } else {
            glColor3f(1.0f, 0.8f, 0.2f);
            draw_sphere_smooth(0.22f, 12);
        }
        glPopMatrix();
    }
    glEnable(GL_TEXTURE_2D);
}

void render_weapon_model(GameEngine *engine) {
    float sway = sinf(engine->player.head_bob * 1.3f) * 6.0f;
    float recoil = engine->player.shoot_cooldown > 0.0f ? engine->player.shoot_cooldown * 35.0f : 0.0f;

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, WINDOW_WIDTH, WINDOW_HEIGHT, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    float x = WINDOW_WIDTH * 0.72f + sway;
    float y = WINDOW_HEIGHT * 0.80f + recoil;

    glBegin(GL_QUADS);
    glColor3f(0.15f, 0.15f, 0.18f);
    glVertex2f(x - 140, y - 30);
    glVertex2f(x + 90, y - 30);
    glVertex2f(x + 90, y + 55);
    glVertex2f(x - 140, y + 55);

    glColor3f(0.35f, 0.35f, 0.4f);
    glVertex2f(x - 30, y - 55);
    glVertex2f(x + 180, y - 55);
    glVertex2f(x + 180, y - 18);
    glVertex2f(x - 30, y - 18);
    glEnd();

    glBegin(GL_QUADS);
    glColor3f(0.95f, 0.75f, 0.15f);
    glVertex2f(x + 175, y - 49);
    glVertex2f(x + 210, y - 49);
    glVertex2f(x + 210, y - 24);
    glVertex2f(x + 175, y - 24);
    glEnd();

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
}

void render_projectiles(GameEngine *engine) {
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (!engine->projectiles[i].active) continue;
        
        Projectile *p = &engine->projectiles[i];
        
        glPushMatrix();
        glTranslatef(p->position.x, p->position.y, p->position.z);
        
        glColor3f(p->color.x, p->color.y, p->color.z);
        
        glBegin(GL_TRIANGLES);
        for (int j = 0; j < 8; j++) {
            float angle1 = j * M_PI / 4.0f;
            float angle2 = (j + 1) * M_PI / 4.0f;
            
            glVertex3f(0, 0, 0);
            glVertex3f(cosf(angle1) * 0.1f, sinf(angle1) * 0.1f, 0);
            glVertex3f(cosf(angle2) * 0.1f, sinf(angle2) * 0.1f, 0);
        }
        glEnd();
        
        glPopMatrix();
    }
    
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
}

void render_particles(GameEngine *engine) {
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); // Additive blending para efectos brillantes
    
    glBegin(GL_QUADS);
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (engine->particles[i].life <= 0.0f) continue;
        
        Particle *p = &engine->particles[i];
        float alpha = p->life / 1.0f;
        if (alpha > 1.0f) alpha = 1.0f;
        
        // Brillo adicional en partículas jóvenes
        float brightness = 1.0f + (alpha * 0.5f);
        
        glColor4f(p->color.x * brightness, 
                  p->color.y * brightness, 
                  p->color.z * brightness, 
                  alpha * p->color.w * 0.8f);
        
        float s = p->size * (1.0f + (1.0f - alpha) * 0.3f); // Expanden al morir
        
        // Billboard hacia la cámara
        glVertex3f(p->position.x - s, p->position.y - s, p->position.z);
        glVertex3f(p->position.x + s, p->position.y - s, p->position.z);
        glVertex3f(p->position.x + s, p->position.y + s, p->position.z);
        glVertex3f(p->position.x - s, p->position.y + s, p->position.z);
    }
    glEnd();
    
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_TRUE);
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
}

void render_minimap(GameEngine *engine) {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, WINDOW_WIDTH, WINDOW_HEIGHT, 0, -1, 1);
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    int mapSize = 150;
    int mapX = WINDOW_WIDTH - mapSize - 20;
    int mapY = 20;
    float cellSize = (float)mapSize / MAP_SIZE;
    
    // Background
    glColor4f(0.0f, 0.0f, 0.0f, 0.7f);
    glBegin(GL_QUADS);
    glVertex2f(mapX - 5, mapY - 5);
    glVertex2f(mapX + mapSize + 5, mapY - 5);
    glVertex2f(mapX + mapSize + 5, mapY + mapSize + 5);
    glVertex2f(mapX - 5, mapY + mapSize + 5);
    glEnd();
    
    // Map
    for (int y = 0; y < MAP_SIZE; y++) {
        for (int x = 0; x < MAP_SIZE; x++) {
            float px = mapX + x * cellSize;
            float py = mapY + y * cellSize;
            
            if (engine->map[y][x] != 0) {
                glColor3f(0.4f, 0.4f, 0.4f);
            } else {
                glColor3f(0.1f, 0.1f, 0.1f);
            }
            
            glBegin(GL_QUADS);
            glVertex2f(px, py);
            glVertex2f(px + cellSize, py);
            glVertex2f(px + cellSize, py + cellSize);
            glVertex2f(px, py + cellSize);
            glEnd();
        }
    }
    
    // Player
    float px = mapX + engine->player.position.x * cellSize;
    float py = mapY + engine->player.position.z * cellSize;
    
    glColor3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_TRIANGLES);
    float angle = engine->player.yaw;
    glVertex2f(px + cosf(angle) * cellSize * 0.8f, py + sinf(angle) * cellSize * 0.8f);
    glVertex2f(px + cosf(angle + 2.5f) * cellSize * 0.5f, py + sinf(angle + 2.5f) * cellSize * 0.5f);
    glVertex2f(px + cosf(angle - 2.5f) * cellSize * 0.5f, py + sinf(angle - 2.5f) * cellSize * 0.5f);
    glEnd();
    
    // Enemies
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!engine->enemies[i].active) continue;
        
        float ex = mapX + engine->enemies[i].position.x * cellSize;
        float ey = mapY + engine->enemies[i].position.z * cellSize;
        
        glColor3f(1.0f, 0.0f, 0.0f);
        glBegin(GL_QUADS);
        glVertex2f(ex - 2, ey - 2);
        glVertex2f(ex + 2, ey - 2);
        glVertex2f(ex + 2, ey + 2);
        glVertex2f(ex - 2, ey + 2);
        glEnd();
    }
    
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);
}

void render_hud(GameEngine *engine) {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, WINDOW_WIDTH, WINDOW_HEIGHT, 0, -1, 1);
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    // Health bar
    glColor3f(0.8f, 0.0f, 0.0f);
    glBegin(GL_QUADS);
    glVertex2f(20, WINDOW_HEIGHT - 40);
    glVertex2f(220, WINDOW_HEIGHT - 40);
    glVertex2f(220, WINDOW_HEIGHT - 20);
    glVertex2f(20, WINDOW_HEIGHT - 20);
    glEnd();

    float ammoPct = engine->player.ammo / 300.0f;
    if (ammoPct > 1.0f) ammoPct = 1.0f;
    glColor3f(0.1f, 0.2f, 0.6f);
    glBegin(GL_QUADS);
    glVertex2f(20, WINDOW_HEIGHT - 68);
    glVertex2f(220, WINDOW_HEIGHT - 68);
    glVertex2f(220, WINDOW_HEIGHT - 48);
    glVertex2f(20, WINDOW_HEIGHT - 48);
    glEnd();
    glColor3f(0.2f, 0.7f, 1.0f);
    glBegin(GL_QUADS);
    glVertex2f(20, WINDOW_HEIGHT - 68);
    glVertex2f(20 + 200 * ammoPct, WINDOW_HEIGHT - 68);
    glVertex2f(20 + 200 * ammoPct, WINDOW_HEIGHT - 48);
    glVertex2f(20, WINDOW_HEIGHT - 48);
    glEnd();
    
    float healthPercent = (float)engine->player.health / (float)engine->player.max_health;
    glColor3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_QUADS);
    glVertex2f(20, WINDOW_HEIGHT - 40);
    glVertex2f(20 + 200 * healthPercent, WINDOW_HEIGHT - 40);
    glVertex2f(20 + 200 * healthPercent, WINDOW_HEIGHT - 20);
    glVertex2f(20, WINDOW_HEIGHT - 20);
    glEnd();
    
    // Crosshair
    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_LINES);
    float cx = WINDOW_WIDTH / 2.0f;
    float cy = WINDOW_HEIGHT / 2.0f;
    float spread = 8.0f + engine->player.shoot_cooldown * 26.0f;
    glVertex2f(cx - (10 + spread), cy);
    glVertex2f(cx - spread, cy);
    glVertex2f(cx + spread, cy);
    glVertex2f(cx + (10 + spread), cy);
    glVertex2f(cx, cy - (10 + spread));
    glVertex2f(cx, cy - spread);
    glVertex2f(cx, cy + spread);
    glVertex2f(cx, cy + (10 + spread));
    glEnd();
    
    // Weapon indicator (cooldown)
    if (engine->player.shoot_cooldown > 0.0f) {
        glColor4f(1.0f, 0.5f, 0.0f, 0.5f);
    } else {
        glColor4f(0.0f, 1.0f, 0.0f, 0.5f);
    }
    glBegin(GL_QUADS);
    glVertex2f(WINDOW_WIDTH/2 - 30, WINDOW_HEIGHT - 80);
    glVertex2f(WINDOW_WIDTH/2 + 30, WINDOW_HEIGHT - 80);
    glVertex2f(WINDOW_WIDTH/2 + 30, WINDOW_HEIGHT - 50);
    glVertex2f(WINDOW_WIDTH/2 - 30, WINDOW_HEIGHT - 50);
    glEnd();

    // Wave meter
    glColor4f(0.0f, 0.0f, 0.0f, 0.55f);
    glBegin(GL_QUADS);
    glVertex2f(20, 20); glVertex2f(260, 20); glVertex2f(260, 58); glVertex2f(20, 58);
    glEnd();
    float wf = (engine->wave % 20) / 20.0f;
    glColor3f(0.9f, 0.6f, 0.2f);
    glBegin(GL_QUADS);
    glVertex2f(26, 30); glVertex2f(26 + 220.0f * wf, 30); glVertex2f(26 + 220.0f * wf, 48); glVertex2f(26, 48);
    glEnd();

    // Enemies alive bar
    float alivePct = engine->enemies_alive / (float)MAX_ACTIVE_ENEMIES;
    glColor4f(0.0f, 0.0f, 0.0f, 0.50f);
    glBegin(GL_QUADS);
    glVertex2f(20, 64); glVertex2f(260, 64); glVertex2f(260, 94); glVertex2f(20, 94);
    glEnd();
    glColor3f(0.95f, 0.18f, 0.18f);
    glBegin(GL_QUADS);
    glVertex2f(26, 72); glVertex2f(26 + 220.0f * alivePct, 72); glVertex2f(26 + 220.0f * alivePct, 86); glVertex2f(26, 86);
    glEnd();

    // FPS counter (7-segment style, 3 digits)
    int fps_val = (int)(engine->fps + 0.5f);
    if (fps_val < 0) fps_val = 0;
    if (fps_val > 999) fps_val = 999;

    int d[3] = {(fps_val / 100) % 10, (fps_val / 10) % 10, fps_val % 10};
    int seg[10][7] = {
        {1,1,1,1,1,1,0},{0,1,1,0,0,0,0},{1,1,0,1,1,0,1},{1,1,1,1,0,0,1},{0,1,1,0,0,1,1},
        {1,0,1,1,0,1,1},{1,0,1,1,1,1,1},{1,1,1,0,0,0,0},{1,1,1,1,1,1,1},{1,1,1,1,0,1,1}
    };
    float sx = WINDOW_WIDTH - 168.0f;
    float sy = WINDOW_HEIGHT - 60.0f;
    float w = 26.0f, h = 40.0f, t = 4.0f, gap = 8.0f;
    glColor4f(0.0f, 0.0f, 0.0f, 0.55f);
    glBegin(GL_QUADS);
    glVertex2f(sx - 12, sy - 10);
    glVertex2f(sx + 3 * (w + gap) + 12, sy - 10);
    glVertex2f(sx + 3 * (w + gap) + 12, sy + h + 10);
    glVertex2f(sx - 12, sy + h + 10);
    glEnd();

    for (int k = 0; k < 3; k++) {
        float x = sx + k * (w + gap);
        float y = sy;
        int n = d[k];
        glColor3f(0.15f, 0.18f, 0.2f);
        glBegin(GL_QUADS); // all off segments backdrop
        glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + t); glVertex2f(x, y + t); // a
        glVertex2f(x + w - t, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h/2); glVertex2f(x + w - t, y + h/2); // b
        glVertex2f(x + w - t, y + h/2); glVertex2f(x + w, y + h/2); glVertex2f(x + w, y + h); glVertex2f(x + w - t, y + h); // c
        glVertex2f(x, y + h - t); glVertex2f(x + w, y + h - t); glVertex2f(x + w, y + h); glVertex2f(x, y + h); // d
        glVertex2f(x, y + h/2); glVertex2f(x + t, y + h/2); glVertex2f(x + t, y + h); glVertex2f(x, y + h); // e
        glVertex2f(x, y); glVertex2f(x + t, y); glVertex2f(x + t, y + h/2); glVertex2f(x, y + h/2); // f
        glVertex2f(x, y + h/2 - t/2); glVertex2f(x + w, y + h/2 - t/2); glVertex2f(x + w, y + h/2 + t/2); glVertex2f(x, y + h/2 + t/2); // g
        glEnd();

        glColor3f(0.2f, 1.0f, 0.4f);
        glBegin(GL_QUADS);
        if (seg[n][0]) { glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + t); glVertex2f(x, y + t); }
        if (seg[n][1]) { glVertex2f(x + w - t, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h/2); glVertex2f(x + w - t, y + h/2); }
        if (seg[n][2]) { glVertex2f(x + w - t, y + h/2); glVertex2f(x + w, y + h/2); glVertex2f(x + w, y + h); glVertex2f(x + w - t, y + h); }
        if (seg[n][3]) { glVertex2f(x, y + h - t); glVertex2f(x + w, y + h - t); glVertex2f(x + w, y + h); glVertex2f(x, y + h); }
        if (seg[n][4]) { glVertex2f(x, y + h/2); glVertex2f(x + t, y + h/2); glVertex2f(x + t, y + h); glVertex2f(x, y + h); }
        if (seg[n][5]) { glVertex2f(x, y); glVertex2f(x + t, y); glVertex2f(x + t, y + h/2); glVertex2f(x, y + h/2); }
        if (seg[n][6]) { glVertex2f(x, y + h/2 - t/2); glVertex2f(x + w, y + h/2 - t/2); glVertex2f(x + w, y + h/2 + t/2); glVertex2f(x, y + h/2 + t/2); }
        glEnd();
    }

    // Kills 3 digits (top-right)
    int kills = engine->total_kills;
    if (kills > 999) kills = 999;
    int kd[3] = {(kills / 100) % 10, (kills / 10) % 10, kills % 10};
    float kx = WINDOW_WIDTH - 168.0f;
    float ky = 24.0f;
    float kw = 26.0f, kh = 40.0f, kt = 4.0f, kg = 8.0f;
    int seg2[10][7] = {
        {1,1,1,1,1,1,0},{0,1,1,0,0,0,0},{1,1,0,1,1,0,1},{1,1,1,1,0,0,1},{0,1,1,0,0,1,1},
        {1,0,1,1,0,1,1},{1,0,1,1,1,1,1},{1,1,1,0,0,0,0},{1,1,1,1,1,1,1},{1,1,1,1,0,1,1}
    };
    glColor4f(0.0f, 0.0f, 0.0f, 0.55f);
    glBegin(GL_QUADS);
    glVertex2f(kx - 12, ky - 10);
    glVertex2f(kx + 3 * (kw + kg) + 12, ky - 10);
    glVertex2f(kx + 3 * (kw + kg) + 12, ky + kh + 10);
    glVertex2f(kx - 12, ky + kh + 10);
    glEnd();
    for (int idx = 0; idx < 3; idx++) {
        float x = kx + idx * (kw + kg);
        float y = ky;
        int n = kd[idx];
        glColor3f(1.0f, 0.9f, 0.2f);
        glBegin(GL_QUADS);
        if (seg2[n][0]) { glVertex2f(x, y); glVertex2f(x + kw, y); glVertex2f(x + kw, y + kt); glVertex2f(x, y + kt); }
        if (seg2[n][1]) { glVertex2f(x + kw - kt, y); glVertex2f(x + kw, y); glVertex2f(x + kw, y + kh/2); glVertex2f(x + kw - kt, y + kh/2); }
        if (seg2[n][2]) { glVertex2f(x + kw - kt, y + kh/2); glVertex2f(x + kw, y + kh/2); glVertex2f(x + kw, y + kh); glVertex2f(x + kw - kt, y + kh); }
        if (seg2[n][3]) { glVertex2f(x, y + kh - kt); glVertex2f(x + kw, y + kh - kt); glVertex2f(x + kw, y + kh); glVertex2f(x, y + kh); }
        if (seg2[n][4]) { glVertex2f(x, y + kh/2); glVertex2f(x + kt, y + kh/2); glVertex2f(x + kt, y + kh); glVertex2f(x, y + kh); }
        if (seg2[n][5]) { glVertex2f(x, y); glVertex2f(x + kt, y); glVertex2f(x + kt, y + kh/2); glVertex2f(x, y + kh/2); }
        if (seg2[n][6]) { glVertex2f(x, y + kh/2 - kt/2); glVertex2f(x + kw, y + kh/2 - kt/2); glVertex2f(x + kw, y + kh/2 + kt/2); glVertex2f(x, y + kh/2 + kt/2); }
        glEnd();
    }

    // Damage flash
    if (engine->damage_flash > 0.01f) {
        glColor4f(1.0f, 0.0f, 0.0f, 0.22f * engine->damage_flash);
        glBegin(GL_QUADS);
        glVertex2f(0, 0);
        glVertex2f(WINDOW_WIDTH, 0);
        glVertex2f(WINDOW_WIDTH, WINDOW_HEIGHT);
        glVertex2f(0, WINDOW_HEIGHT);
        glEnd();
    }

    // Directional damage indicators
    if (engine->damage_dir_front > 0.01f) {
        glColor4f(1.0f, 0.1f, 0.1f, 0.35f * engine->damage_dir_front);
        glBegin(GL_TRIANGLES);
        glVertex2f(WINDOW_WIDTH / 2.0f, 28);
        glVertex2f(WINDOW_WIDTH / 2.0f - 20, 62);
        glVertex2f(WINDOW_WIDTH / 2.0f + 20, 62);
        glEnd();
    }
    if (engine->damage_dir_back > 0.01f) {
        glColor4f(1.0f, 0.1f, 0.1f, 0.35f * engine->damage_dir_back);
        glBegin(GL_TRIANGLES);
        glVertex2f(WINDOW_WIDTH / 2.0f, WINDOW_HEIGHT - 28);
        glVertex2f(WINDOW_WIDTH / 2.0f - 20, WINDOW_HEIGHT - 62);
        glVertex2f(WINDOW_WIDTH / 2.0f + 20, WINDOW_HEIGHT - 62);
        glEnd();
    }
    if (engine->damage_dir_left > 0.01f) {
        glColor4f(1.0f, 0.1f, 0.1f, 0.35f * engine->damage_dir_left);
        glBegin(GL_TRIANGLES);
        glVertex2f(24, WINDOW_HEIGHT / 2.0f);
        glVertex2f(56, WINDOW_HEIGHT / 2.0f - 18);
        glVertex2f(56, WINDOW_HEIGHT / 2.0f + 18);
        glEnd();
    }
    if (engine->damage_dir_right > 0.01f) {
        glColor4f(1.0f, 0.1f, 0.1f, 0.35f * engine->damage_dir_right);
        glBegin(GL_TRIANGLES);
        glVertex2f(WINDOW_WIDTH - 24, WINDOW_HEIGHT / 2.0f);
        glVertex2f(WINDOW_WIDTH - 56, WINDOW_HEIGHT / 2.0f - 18);
        glVertex2f(WINDOW_WIDTH - 56, WINDOW_HEIGHT / 2.0f + 18);
        glEnd();
    }

    // Wave banner
    if (engine->wave_banner > 0.01f) {
        float a = engine->wave_banner > 1.0f ? 1.0f : engine->wave_banner;
        glColor4f(0.2f, 0.9f, 1.0f, 0.35f * a);
        glBegin(GL_QUADS);
        glVertex2f(WINDOW_WIDTH / 2.0f - 220, 80);
        glVertex2f(WINDOW_WIDTH / 2.0f + 220, 80);
        glVertex2f(WINDOW_WIDTH / 2.0f + 220, 130);
        glVertex2f(WINDOW_WIDTH / 2.0f - 220, 130);
        glEnd();
    }
    
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);
}

void render_frame(GameEngine *engine) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Set up 3D perspective
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspect = (float)WINDOW_WIDTH / (float)WINDOW_HEIGHT;
    float fov = 75.0f;
    float nearPlane = 0.1f;
    float farPlane = 100.0f;
    float f = 1.0f / tanf(fov * M_PI / 360.0f);
    
    GLfloat perspective[16] = {
        f/aspect, 0, 0, 0,
        0, f, 0, 0,
        0, 0, (farPlane+nearPlane)/(nearPlane-farPlane), -1,
        0, 0, (2*farPlane*nearPlane)/(nearPlane-farPlane), 0
    };
    glLoadMatrixf(perspective);
    
    // Set up camera
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    
    Vec3 center = vec3_add(engine->player.position, engine->player.front);
    
    GLfloat m[16];
    Vec3 forward = vec3_normalize(vec3_sub(center, engine->player.position));
    Vec3 s = vec3_normalize(vec3_cross(forward, engine->player.up));
    Vec3 u = vec3_cross(s, forward);
    
    m[0] = s.x; m[4] = s.y; m[8] = s.z; m[12] = -vec3_dot(s, engine->player.position);
    m[1] = u.x; m[5] = u.y; m[9] = u.z; m[13] = -vec3_dot(u, engine->player.position);
    m[2] = -forward.x; m[6] = -forward.y; m[10] = -forward.z; m[14] = vec3_dot(forward, engine->player.position);
    m[3] = 0; m[7] = 0; m[11] = 0; m[15] = 1;
    
    glLoadMatrixf(m);
    
    // Update light position
    float flicker = 0.9f + 0.1f * sinf((float)engine->last_frame_time * 18.0f);
    GLfloat light_pos[] = {
        engine->player.position.x,
        engine->player.position.y + 5.0f,
        engine->player.position.z,
        1.0f
    };
    GLfloat light_diff[] = {0.75f * flicker, 0.72f * flicker, 0.7f * flicker, 1.0f};
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diff);
    glLightfv(GL_LIGHT0, GL_POSITION, light_pos);
    
    // Render world
    render_floor_ceiling(engine);
    render_walls(engine);
    render_enemies(engine);
    render_items(engine);
    render_projectiles(engine);
    render_particles(engine);
    
    // Render HUD
    render_hud(engine);
    render_weapon_model(engine);
    render_minimap(engine);
    
    glXSwapBuffers(engine->display, engine->window);
}

// ============ INPUT HANDLING ============

void handle_input(GameEngine *engine) {
    XEvent event;
    
    while (XPending(engine->display) > 0) {
        XNextEvent(engine->display, &event);
        
        switch (event.type) {
            case KeyPress: {
                KeySym key = XLookupKeysym(&event.xkey, 0);
                if (key < 256) {
                    engine->keys[key] = 1;
                }
                
                if (key == XK_Escape) {
                    engine->running = 0;
                }
                if (key == XK_space || key == ' ') {
                    player_shoot(engine);
                }
                break;
            }
            
            case KeyRelease: {
                KeySym key = XLookupKeysym(&event.xkey, 0);
                if (key < 256) {
                    engine->keys[key] = 0;
                }
                break;
            }
            
            case MotionNotify: {
                int centerX = WINDOW_WIDTH / 2;
                int centerY = WINDOW_HEIGHT / 2;
                
                int deltaX = event.xmotion.x - centerX;
                int deltaY = event.xmotion.y - centerY;
                
                float sensitivity = 0.002f;
                engine->player.yaw += deltaX * sensitivity;
                engine->player.pitch -= deltaY * sensitivity;
                
                // Clamp pitch
                if (engine->player.pitch > M_PI / 2.0f - 0.1f) {
                    engine->player.pitch = M_PI / 2.0f - 0.1f;
                }
                if (engine->player.pitch < -M_PI / 2.0f + 0.1f) {
                    engine->player.pitch = -M_PI / 2.0f + 0.1f;
                }
                
                // Re-center cursor
                XWarpPointer(engine->display, None, engine->window, 0, 0, 0, 0, centerX, centerY);
                break;
            }
        }
    }
}

// ============ MAIN LOOP ============

void engine_run(GameEngine *engine) {
    while (engine->running) {
        // Calculate delta time
        struct timeval tv;
        gettimeofday(&tv, NULL);
        double current_time = tv.tv_sec + tv.tv_usec / 1000000.0;
        engine->delta_time = current_time - engine->last_frame_time;
        engine->last_frame_time = current_time;
        
        // Cap delta time
        if (engine->delta_time > 0.1) engine->delta_time = 0.1;

        engine->fps_accumulator += engine->delta_time;
        engine->fps_frames++;
        if (engine->fps_accumulator >= 0.25) {
            engine->fps = (float)(engine->fps_frames / engine->fps_accumulator);
            engine->fps_accumulator = 0.0;
            engine->fps_frames = 0;
        }
        
        handle_input(engine);
        update_game(engine);
        render_frame(engine);
        
        // Cap framerate to ~60 FPS
        usleep(16666);
    }
}
