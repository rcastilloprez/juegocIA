#include "gl_engine.h"
#include <unistd.h>

#define M_PI 3.14159265358979323846

int show_3d_menu(Display *display) {
    static int visual_attribs[] = {GLX_RGBA, GLX_DEPTH_SIZE, 24, GLX_DOUBLEBUFFER, None};
    
    XVisualInfo *vi = glXChooseVisual(display, 0, visual_attribs);
    if (!vi) return 0;
    
    Colormap cmap = XCreateColormap(display, RootWindow(display, vi->screen), vi->visual, AllocNone);
    XSetWindowAttributes swa;
    swa.colormap = cmap;
    swa.event_mask = ExposureMask | KeyPressMask | ButtonPressMask;
    
    Window window = XCreateWindow(display, RootWindow(display, vi->screen),
                                   0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, 0,
                                   vi->depth, InputOutput, vi->visual,
                                   CWColormap | CWEventMask, &swa);
    
    XStoreName(display, window, "DUNGEON QUEST 3D");
    XMapWindow(display, window);
    
    GLXContext glc = glXCreateContext(display, vi, NULL, GL_TRUE);
    glXMakeCurrent(display, window, glc);
    
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    GLfloat light_pos[] = {5.0f, 10.0f, 5.0f, 1.0f};
    GLfloat light_amb[] = {0.3f, 0.3f, 0.4f, 1.0f};
    GLfloat light_diff[] = {1.0f, 1.0f, 1.0f, 1.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, light_pos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light_amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diff);
    
    glClearColor(0.02f, 0.02f, 0.05f, 1.0f);
    
    struct timeval tv;
    gettimeofday(&tv, NULL);
    double start_time = tv.tv_sec + tv.tv_usec / 1000000.0;
    
    int running = 1;
    while (running) {
        while (XPending(display)) {
            XEvent event;
            XNextEvent(display, &event);
            if (event.type == KeyPress || event.type == ButtonPress) running = 0;
        }
        
        gettimeofday(&tv, NULL);
        float menu_time = (tv.tv_sec + tv.tv_usec / 1000000.0) - start_time;
        
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        float aspect = (float)WINDOW_WIDTH / (float)WINDOW_HEIGHT;
        float f = 1.0f / tanf(60.0f * M_PI / 360.0f);
        GLfloat perspective[16] = {f/aspect, 0, 0, 0, 0, f, 0, 0, 0, 0, -1.01f, -1, 0, 0, -0.201f, 0};
        glLoadMatrixf(perspective);
        
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        
        float cam_angle = menu_time * 0.3f;
        Vec3 eye = {sinf(cam_angle) * 15.0f, 8.0f + sinf(menu_time * 0.5f) * 2.0f, cosf(cam_angle) * 15.0f};
        Vec3 center = {0, 3, 0};
        Vec3 up = {0, 1, 0};
        Vec3 forward = vec3_normalize(vec3_sub(center, eye));
        Vec3 s = vec3_normalize(vec3_cross(forward, up));
        Vec3 u = vec3_cross(s, forward);
        
        GLfloat m[16];
        m[0] = s.x; m[4] = s.y; m[8] = s.z; m[12] = -vec3_dot(s, eye);
        m[1] = u.x; m[5] = u.y; m[9] = u.z; m[13] = -vec3_dot(u, eye);
        m[2] = -forward.x; m[6] = -forward.y; m[10] = -forward.z; m[14] = vec3_dot(forward, eye);
        m[3] = 0; m[7] = 0; m[11] = 0; m[15] = 1;
        glLoadMatrixf(m);
        
        GLfloat light_position[] = {eye.x, eye.y, eye.z, 1.0f};
        glLightfv(GL_LIGHT0, GL_POSITION, light_position);
        
        for (int i = 0; i < 7; i++) {
            glPushMatrix();
            glTranslatef((i - 3) * 2.5f, 6.0f + sinf(menu_time * 2.0f + i * 0.5f) * 0.5f, 0);
            glRotatef(menu_time * 50.0f + i * 30.0f, 0, 1, 0);
            glRotatef(menu_time * 35.0f + i * 30.0f, 1, 0, 0);
            float hue = menu_time + i * 0.2f;
            glColor3f(0.5f + 0.5f * sinf(hue), 0.5f + 0.5f * sinf(hue + 2.1f), 0.5f + 0.5f * sinf(hue + 4.2f));
            draw_cube_detailed(1.2f);
            glPopMatrix();
        }
        
        for (int i = 0; i < 5; i++) {
            glPushMatrix();
            glTranslatef((i - 2) * 2.0f, 3.5f + sinf(menu_time * 2.5f + i * 0.4f) * 0.3f, 0);
            glRotatef(-menu_time * 40.0f + i * 25.0f, 0, 1, 0);
            glColor3f(0.9f, 0.7f, 0.2f);
            draw_cube_detailed(0.9f);
            glPopMatrix();
        }
        
        for (int i = 0; i < 12; i++) {
            float angle = menu_time * 0.8f + i * M_PI / 6.0f;
            glPushMatrix();
            glTranslatef(cosf(angle) * 12.0f, 3.0f + sinf(menu_time * 3.0f + i) * 1.5f, sinf(angle) * 12.0f);
            float hue = menu_time + i * 0.5f;
            glColor3f(0.3f + 0.3f * sinf(hue), 0.3f + 0.3f * sinf(hue + 2.1f), 0.3f + 0.3f * sinf(hue + 4.2f));
            draw_sphere_smooth(0.5f, 12);
            glPopMatrix();
        }
        
        for (int i = 0; i < 5; i++) {
            float angle = menu_time * 0.6f + i * M_PI * 2.0f / 5.0f;
            glPushMatrix();
            glTranslatef(cosf(angle) * 8.0f, 1.5f + sinf(menu_time * 2.0f + i * 1.3f) * 1.0f, sinf(angle) * 8.0f);
            glRotatef(-cam_angle * 180.0f / M_PI + 180, 0, 1, 0);
            Enemy demo_enemy;
            demo_enemy.color = (Vec3){0.5f + 0.5f * sinf(i * 1.5f), 0.5f + 0.5f * sinf(i * 1.5f + 2.1f), 0.5f + 0.5f * sinf(i * 1.5f + 4.2f)};
            demo_enemy.scale = 1.0f;
            demo_enemy.animation_time = menu_time + i;
            demo_enemy.enemy_type = i % 3;
            draw_enemy_model(&demo_enemy, demo_enemy.enemy_type, demo_enemy.animation_time);
            glPopMatrix();
        }
        
        glPushMatrix();
        glBegin(GL_QUADS);
        glNormal3f(0, 1, 0);
        for (int x = -20; x < 20; x++) {
            for (int z = -20; z < 20; z++) {
                float brightness = 0.1f + 0.1f * ((x + z) % 2);
                glColor3f(brightness, brightness, brightness + 0.05f);
                glVertex3f(x, 0, z); glVertex3f(x+1, 0, z); glVertex3f(x+1, 0, z+1); glVertex3f(x, 0, z+1);
            }
        }
        glEnd();
        glPopMatrix();
        
        glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
        glOrtho(0, WINDOW_WIDTH, WINDOW_HEIGHT, 0, -1, 1);
        glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
        glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING);
        
        float pulse = 0.7f + 0.3f * sinf(menu_time * 3.0f);
        int box_x = (WINDOW_WIDTH - 400) / 2, box_y = WINDOW_HEIGHT - 150;
        glBegin(GL_QUADS);
        glColor4f(0.0f, 0.0f, 0.0f, 0.7f);
        glVertex2f(box_x - 5, box_y - 5); glVertex2f(box_x + 405, box_y - 5);
        glVertex2f(box_x + 405, box_y + 85); glVertex2f(box_x - 5, box_y + 85);
        glColor4f(0.2f + pulse * 0.8f, 0.9f, 0.2f + pulse * 0.8f, 0.9f);
        glVertex2f(box_x, box_y); glVertex2f(box_x + 400, box_y);
        glVertex2f(box_x + 400, box_y + 80); glVertex2f(box_x, box_y + 80);
        glEnd();
        
        glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
        glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW);
        
        glXSwapBuffers(display, window);
        usleep(16666);
    }
    
    glXMakeCurrent(display, None, NULL);
    glXDestroyContext(display, glc);
    XDestroyWindow(display, window);
    return 1;
}

int main() {
    Display *display = XOpenDisplay(NULL);
    if (!display) {
        fprintf(stderr, "No se pudo abrir display X11\n");
        return 1;
    }
    
    show_3d_menu(display);
    XCloseDisplay(display);
    
    GameEngine engine;
    if (!engine_init(&engine)) {
        fprintf(stderr, "Error al inicializar el motor\n");
        return 1;
    }
    
    engine_run(&engine);
    engine_cleanup(&engine);
    
    return 0;
}
