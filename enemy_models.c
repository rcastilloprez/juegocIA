#include "enemy_models.h"

#define M_PI 3.14159265358979323846

// ============ ULTRA ADVANCED GEOMETRY PRIMITIVES ============

static float g_surface_roughness = 0.0f;
static float g_surface_ridge = 0.0f;

static float surface_noise(float theta, float phi) {
    float n1 = sinf(theta * 9.0f + phi * 5.0f);
    float n2 = cosf(theta * 15.0f - phi * 11.0f);
    float ridged = fabsf(sinf(theta * 18.0f) * cosf(phi * 14.0f));
    return 0.65f * n1 + 0.35f * n2 + g_surface_ridge * (ridged - 0.5f);
}

static int adjust_segments(int segments, float radius, int min_seg, int max_seg) {
    float lod = 1.0f;
    if (radius < 0.035f) lod = 0.45f;
    else if (radius < 0.06f) lod = 0.6f;
    else if (radius < 0.1f) lod = 0.75f;
    int s = (int)(segments * lod);
    if (s < min_seg) s = min_seg;
    if (s > max_seg) s = max_seg;
    return s;
}

// Helper: Set material with specular highlights
static void set_material(float r, float g, float b, float shininess) {
    static float last_r = -1.0f, last_g = -1.0f, last_b = -1.0f, last_s = -1.0f;
    if (fabsf(r - last_r) < 0.0005f &&
        fabsf(g - last_g) < 0.0005f &&
        fabsf(b - last_b) < 0.0005f &&
        fabsf(shininess - last_s) < 0.05f) {
        return;
    }
    last_r = r; last_g = g; last_b = b; last_s = shininess;

    float ambient[] = {r * 0.2f, g * 0.2f, b * 0.2f, 1.0f};
    float diffuse[] = {r, g, b, 1.0f};
    float specular[] = {r * 0.8f + 0.2f, g * 0.8f + 0.2f, b * 0.8f + 0.2f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);
}

// Ultra-smooth subdivided sphere with proper normals
static void draw_sphere_hq(float radius, int subdivisions) {
    int segments = 16 * (1 << subdivisions);
    segments = adjust_segments(segments, radius, 18, 128);
    
    for (int lat = 0; lat < segments; lat++) {
        float theta1 = lat * M_PI / segments;
        float theta2 = (lat + 1) * M_PI / segments;

        glBegin(GL_QUAD_STRIP);
        for (int lon = 0; lon <= segments; lon++) {
            float phi = lon * 2.0f * M_PI / segments;

            float r1 = radius * (1.0f + g_surface_roughness * surface_noise(theta1, phi));
            float x1 = r1 * sinf(theta1) * cosf(phi);
            float y1 = r1 * cosf(theta1);
            float z1 = r1 * sinf(theta1) * sinf(phi);

            float r2 = radius * (1.0f + g_surface_roughness * surface_noise(theta2, phi));
            float x2 = r2 * sinf(theta2) * cosf(phi);
            float y2 = r2 * cosf(theta2);
            float z2 = r2 * sinf(theta2) * sinf(phi);

            glNormal3f(sinf(theta1) * cosf(phi), cosf(theta1), sinf(theta1) * sinf(phi));
            glVertex3f(x1, y1, z1);

            glNormal3f(sinf(theta2) * cosf(phi), cosf(theta2), sinf(theta2) * sinf(phi));
            glVertex3f(x2, y2, z2);
        }
        glEnd();
    }
}

// Icosphere - geodesic sphere (better distribution)
static void draw_icosphere(float radius, int detail __attribute__((unused))) {
    float t = (1.0f + sqrtf(5.0f)) / 2.0f;
    float vertices[][3] = {
        {-1, t, 0}, {1, t, 0}, {-1, -t, 0}, {1, -t, 0},
        {0, -1, t}, {0, 1, t}, {0, -1, -t}, {0, 1, -t},
        {t, 0, -1}, {t, 0, 1}, {-t, 0, -1}, {-t, 0, 1}
    };
    
    int faces[][3] = {
        {0, 11, 5}, {0, 5, 1}, {0, 1, 7}, {0, 7, 10}, {0, 10, 11},
        {1, 5, 9}, {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
        {3, 9, 4}, {3, 4, 2}, {3, 2, 6}, {3, 6, 8}, {3, 8, 9},
        {4, 9, 5}, {2, 4, 11}, {6, 2, 10}, {8, 6, 7}, {9, 8, 1}
    };
    
    glBegin(GL_TRIANGLES);
    for (int f = 0; f < 20; f++) {
        for (int v = 0; v < 3; v++) {
            float x = vertices[faces[f][v]][0];
            float y = vertices[faces[f][v]][1];
            float z = vertices[faces[f][v]][2];
            float len = sqrtf(x*x + y*y + z*z);
            x = x / len * radius;
            y = y / len * radius;
            z = z / len * radius;
            glNormal3f(x / radius, y / radius, z / radius);
            glVertex3f(x, y, z);
        }
    }
    glEnd();
}

// ============ ADVANCED GEOMETRY PRIMITIVES ============

static void draw_torus(float major, float minor, int major_segs, int minor_segs) {
    for (int i = 0; i < major_segs; i++) {
        float theta1 = (i * 2.0f * M_PI) / major_segs;
        float theta2 = ((i + 1) * 2.0f * M_PI) / major_segs;
        
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= minor_segs; j++) {
            float phi = (j * 2.0f * M_PI) / minor_segs;
            float cosPhi = cosf(phi), sinPhi = sinf(phi);
            
            for (int k = 0; k < 2; k++) {
                float theta = (k == 0) ? theta1 : theta2;
                float cosTheta = cosf(theta), sinTheta = sinf(theta);
                
                float x = (major + minor * cosPhi) * cosTheta;
                float y = minor * sinPhi;
                float z = (major + minor * cosPhi) * sinTheta;
                
                float nx = cosPhi * cosTheta;
                float ny = sinPhi;
                float nz = cosPhi * sinTheta;
                
                glNormal3f(nx, ny, nz);
                glVertex3f(x, y, z);
            }
        }
        glEnd();
    }
}

// Detailed gear/cog primitive
static void draw_gear(float inner_r, float outer_r, float height, int teeth) {
    float tooth_angle = 2.0f * M_PI / teeth;
    
    // Draw teeth
    for (int i = 0; i < teeth; i++) {
        float angle1 = i * tooth_angle;
        float angle2 = (i + 0.4f) * tooth_angle;
        float angle3 = (i + 0.6f) * tooth_angle;
        float angle4 = (i + 1.0f) * tooth_angle;
        
        // Top face
        glBegin(GL_QUAD_STRIP);
        glNormal3f(0, 1, 0);
        glVertex3f(inner_r * cosf(angle1), height * 0.5f, inner_r * sinf(angle1));
        glVertex3f(outer_r * cosf(angle2), height * 0.5f, outer_r * sinf(angle2));
        glVertex3f(inner_r * cosf(angle4), height * 0.5f, inner_r * sinf(angle4));
        glVertex3f(outer_r * cosf(angle3), height * 0.5f, outer_r * sinf(angle3));
        glEnd();
        
        // Bottom face
        glBegin(GL_QUAD_STRIP);
        glNormal3f(0, -1, 0);
        glVertex3f(inner_r * cosf(angle1), -height * 0.5f, inner_r * sinf(angle1));
        glVertex3f(outer_r * cosf(angle2), -height * 0.5f, outer_r * sinf(angle2));
        glVertex3f(inner_r * cosf(angle4), -height * 0.5f, inner_r * sinf(angle4));
        glVertex3f(outer_r * cosf(angle3), -height * 0.5f, outer_r * sinf(angle3));
        glEnd();
        
        // Outer tooth faces
        glBegin(GL_QUADS);
        Vec3 n = vec3_normalize((Vec3){cosf((angle2 + angle3) * 0.5f), 0, sinf((angle2 + angle3) * 0.5f)});
        glNormal3f(n.x, n.y, n.z);
        glVertex3f(outer_r * cosf(angle2), height * 0.5f, outer_r * sinf(angle2));
        glVertex3f(outer_r * cosf(angle3), height * 0.5f, outer_r * sinf(angle3));
        glVertex3f(outer_r * cosf(angle3), -height * 0.5f, outer_r * sinf(angle3));
        glVertex3f(outer_r * cosf(angle2), -height * 0.5f, outer_r * sinf(angle2));
        glEnd();
    }
}

// Organic tendon/muscle fiber
static void draw_muscle_fiber(float start[3], float end[3], float thickness, int segments) {
    Vec3 s = {start[0], start[1], start[2]};
    Vec3 e = {end[0], end[1], end[2]};
    Vec3 dir = vec3_normalize(vec3_sub(e, s));
    
    // Find perpendicular vector
    Vec3 up = {0, 1, 0};
    if (fabsf(dir.y) > 0.9f) up = (Vec3){1, 0, 0};
    Vec3 right = vec3_normalize(vec3_cross(dir, up));
    up = vec3_cross(right, dir);
    
    float len = sqrtf(vec3_dot(vec3_sub(e, s), vec3_sub(e, s)));
    int steps = 8;
    
    for (int i = 0; i < steps; i++) {
        float t1 = (float)i / steps;
        float t2 = (float)(i + 1) / steps;
        
        Vec3 p1 = {
            s.x + dir.x * len * t1,
            s.y + dir.y * len * t1,
            s.z + dir.z * len * t1
        };
        Vec3 p2 = {
            s.x + dir.x * len * t2,
            s.y + dir.y * len * t2,
            s.z + dir.z * len * t2
        };
        
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= segments; j++) {
            float angle = j * 2.0f * M_PI / segments;
            float r = thickness * (1.0f - sinf(t1 * M_PI) * 0.15f);
            Vec3 offset = {
                (right.x * cosf(angle) + up.x * sinf(angle)) * r,
                (right.y * cosf(angle) + up.y * sinf(angle)) * r,
                (right.z * cosf(angle) + up.z * sinf(angle)) * r
            };
            
            Vec3 n = vec3_normalize(offset);
            glNormal3f(n.x, n.y, n.z);
            glVertex3f(p1.x + offset.x, p1.y + offset.y, p1.z + offset.z);
            
            r = thickness * (1.0f - sinf(t2 * M_PI) * 0.15f);
            offset = (Vec3){
                (right.x * cosf(angle) + up.x * sinf(angle)) * r,
                (right.y * cosf(angle) + up.y * sinf(angle)) * r,
                (right.z * cosf(angle) + up.z * sinf(angle)) * r
            };
            
            n = vec3_normalize(offset);
            glNormal3f(n.x, n.y, n.z);
            glVertex3f(p2.x + offset.x, p2.y + offset.y, p2.z + offset.z);
        }
        glEnd();
    }
}

// Layered energy shell effect
static void draw_energy_shell(float radius, int layers, float time) {
    for (int layer = 0; layer < layers; layer++) {
        float phase = sinf(time * 3.0f + layer * 0.5f) * 0.5f + 0.5f;
        float r = radius * (1.0f + layer * 0.05f);
        float alpha = 0.6f - layer * 0.1f;
        
        glPushMatrix();
        glColor4f(0.2f + phase * 0.3f, 0.8f + phase * 0.2f, 1.0f, alpha);
        draw_sphere_hq(r, 2);
        glPopMatrix();
    }
}

static void draw_cone(float radius, float height, int segments) {
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < segments; i++) {
        float a0 = (i * 2.0f * M_PI) / segments;
        float a1 = ((i + 1) * 2.0f * M_PI) / segments;
        float x0 = radius * cosf(a0), z0 = radius * sinf(a0);
        float x1 = radius * cosf(a1), z1 = radius * sinf(a1);
        Vec3 n = vec3_normalize((Vec3){(x0 + x1) * 0.5f, radius * 0.9f, (z0 + z1) * 0.5f});
        glNormal3f(n.x, n.y, n.z);
        glVertex3f(0, height * 0.5f, 0);
        glVertex3f(x0, -height * 0.5f, z0);
        glVertex3f(x1, -height * 0.5f, z1);
    }
    glEnd();

    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0, -1, 0);
    glVertex3f(0, -height * 0.5f, 0);
    for (int i = segments; i >= 0; i--) {
        float a = (i * 2.0f * M_PI) / segments;
        glVertex3f(radius * cosf(a), -height * 0.5f, radius * sinf(a));
    }
    glEnd();
}

static void draw_capsule(float radius, float height, int segments) {
    segments = adjust_segments(segments, radius, 16, 104);
    
    // Cylinder middle
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segments; i++) {
        float angle = (i * 2.0f * M_PI) / segments;
        float x = radius * cosf(angle);
        float z = radius * sinf(angle);
        glNormal3f(x / radius, 0, z / radius);
        glVertex3f(x, height * 0.5f, z);
        glVertex3f(x, -height * 0.5f, z);
    }
    glEnd();
    
    // Top hemisphere
    for (int lat = 0; lat < segments / 2; lat++) {
        float theta1 = lat * M_PI / segments;
        float theta2 = (lat + 1) * M_PI / segments;
        
        glBegin(GL_QUAD_STRIP);
        for (int lon = 0; lon <= segments; lon++) {
            float phi = lon * 2.0f * M_PI / segments;
            
            float r1 = radius * (1.0f + g_surface_roughness * surface_noise(theta1, phi));
            float x1 = r1 * sinf(theta1) * cosf(phi);
            float y1 = r1 * cosf(theta1) + height * 0.5f;
            float z1 = r1 * sinf(theta1) * sinf(phi);
            
            float r2 = radius * (1.0f + g_surface_roughness * surface_noise(theta2, phi));
            float x2 = r2 * sinf(theta2) * cosf(phi);
            float y2 = r2 * cosf(theta2) + height * 0.5f;
            float z2 = r2 * sinf(theta2) * sinf(phi);
            
            glNormal3f(sinf(theta1) * cosf(phi), cosf(theta1), sinf(theta1) * sinf(phi));
            glVertex3f(x1, y1, z1);
            
            glNormal3f(sinf(theta2) * cosf(phi), cosf(theta2), sinf(theta2) * sinf(phi));
            glVertex3f(x2, y2, z2);
        }
        glEnd();
    }
    
    // Bottom hemisphere
    for (int lat = segments / 2; lat < segments; lat++) {
        float theta1 = lat * M_PI / segments;
        float theta2 = (lat + 1) * M_PI / segments;
        
        glBegin(GL_QUAD_STRIP);
        for (int lon = 0; lon <= segments; lon++) {
            float phi = lon * 2.0f * M_PI / segments;
            
            float r1 = radius * (1.0f + g_surface_roughness * surface_noise(theta1, phi));
            float x1 = r1 * sinf(theta1) * cosf(phi);
            float y1 = r1 * cosf(theta1) - height * 0.5f;
            float z1 = r1 * sinf(theta1) * sinf(phi);
            
            float r2 = radius * (1.0f + g_surface_roughness * surface_noise(theta2, phi));
            float x2 = r2 * sinf(theta2) * cosf(phi);
            float y2 = r2 * cosf(theta2) - height * 0.5f;
            float z2 = r2 * sinf(theta2) * sinf(phi);
            
            glNormal3f(sinf(theta1) * cosf(phi), cosf(theta1), sinf(theta1) * sinf(phi));
            glVertex3f(x1, y1, z1);
            
            glNormal3f(sinf(theta2) * cosf(phi), cosf(theta2), sinf(theta2) * sinf(phi));
            glVertex3f(x2, y2, z2);
        }
        glEnd();
    }
}

static void draw_crystal(float size, int faces) {
    glBegin(GL_TRIANGLES);
    
    // Top pyramid
    for (int i = 0; i < faces; i++) {
        float a1 = (i * 2.0f * M_PI) / faces;
        float a2 = ((i + 1) * 2.0f * M_PI) / faces;
        
        float x1 = cosf(a1) * size;
        float z1 = sinf(a1) * size;
        float x2 = cosf(a2) * size;
        float z2 = sinf(a2) * size;
        
        Vec3 v1 = {x1, 0, z1};
        Vec3 v2 = {x2, 0, z2};
        Vec3 tip = {0, size * 1.4f, 0};
        Vec3 e1 = vec3_sub(v2, v1);
        Vec3 e2 = vec3_sub(tip, v1);
        Vec3 n = vec3_normalize(vec3_cross(e1, e2));
        
        glNormal3f(n.x, n.y, n.z);
        glVertex3f(v1.x, v1.y, v1.z);
        glVertex3f(v2.x, v2.y, v2.z);
        glVertex3f(tip.x, tip.y, tip.z);
    }
    
    // Bottom pyramid
    for (int i = 0; i < faces; i++) {
        float a1 = (i * 2.0f * M_PI) / faces;
        float a2 = ((i + 1) * 2.0f * M_PI) / faces;
        
        float x1 = cosf(a1) * size;
        float z1 = sinf(a1) * size;
        float x2 = cosf(a2) * size;
        float z2 = sinf(a2) * size;
        
        Vec3 v1 = {x1, 0, z1};
        Vec3 v2 = {x2, 0, z2};
        Vec3 tip = {0, -size * 1.2f, 0};
        Vec3 e1 = vec3_sub(v2, v1);
        Vec3 e2 = vec3_sub(tip, v1);
        Vec3 n = vec3_normalize(vec3_cross(e1, e2));
        
        glNormal3f(n.x, n.y, n.z);
        glVertex3f(v1.x, v1.y, v1.z);
        glVertex3f(tip.x, tip.y, tip.z);
        glVertex3f(v2.x, v2.y, v2.z);
    }
    
    glEnd();
}

static void draw_hexagonal_prism(float radius, float height, int detail __attribute__((unused))) {
    int faces = 6;
    
    // Sides
    glBegin(GL_QUADS);
    for (int i = 0; i < faces; i++) {
        float a1 = (i * 2.0f * M_PI) / faces;
        float a2 = ((i + 1) * 2.0f * M_PI) / faces;
        
        float x1 = radius * cosf(a1);
        float z1 = radius * sinf(a1);
        float x2 = radius * cosf(a2);
        float z2 = radius * sinf(a2);
        
        Vec3 normal = vec3_normalize((Vec3){(x1 + x2) * 0.5f, 0, (z1 + z2) * 0.5f});
        glNormal3f(normal.x, normal.y, normal.z);
        
        glVertex3f(x1, -height * 0.5f, z1);
        glVertex3f(x2, -height * 0.5f, z2);
        glVertex3f(x2, height * 0.5f, z2);
        glVertex3f(x1, height * 0.5f, z1);
    }
    glEnd();
    
    // Top cap
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0, 1, 0);
    glVertex3f(0, height * 0.5f, 0);
    for (int i = 0; i <= faces; i++) {
        float a = (i * 2.0f * M_PI) / faces;
        glVertex3f(radius * cosf(a), height * 0.5f, radius * sinf(a));
    }
    glEnd();
    
    // Bottom cap
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0, -1, 0);
    glVertex3f(0, -height * 0.5f, 0);
    for (int i = faces; i >= 0; i--) {
        float a = (i * 2.0f * M_PI) / faces;
        glVertex3f(radius * cosf(a), -height * 0.5f, radius * sinf(a));
    }
    glEnd();
}

void draw_sphere_smooth(float radius, int segments) {
    segments = adjust_segments(segments, radius, 16, 112);
    
    for (int lat = 0; lat < segments; lat++) {
        float theta1 = lat * M_PI / segments;
        float theta2 = (lat + 1) * M_PI / segments;

        glBegin(GL_QUAD_STRIP);
        for (int lon = 0; lon <= segments; lon++) {
            float phi = lon * 2.0f * M_PI / segments;

            float r1 = radius * (1.0f + g_surface_roughness * surface_noise(theta1, phi));
            float x1 = r1 * sinf(theta1) * cosf(phi);
            float y1 = r1 * cosf(theta1);
            float z1 = r1 * sinf(theta1) * sinf(phi);

            float r2 = radius * (1.0f + g_surface_roughness * surface_noise(theta2, phi));
            float x2 = r2 * sinf(theta2) * cosf(phi);
            float y2 = r2 * cosf(theta2);
            float z2 = r2 * sinf(theta2) * sinf(phi);

            glNormal3f(sinf(theta1) * cosf(phi), cosf(theta1), sinf(theta1) * sinf(phi));
            glVertex3f(x1, y1, z1);

            glNormal3f(sinf(theta2) * cosf(phi), cosf(theta2), sinf(theta2) * sinf(phi));
            glVertex3f(x2, y2, z2);
        }
        glEnd();
    }
}

void draw_cylinder(float radius, float height, int segments) {
    segments = adjust_segments(segments, radius, 12, 96);
    
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segments; i++) {
        float angle = (i * 2.0f * M_PI) / segments;
        float x = radius * cosf(angle);
        float z = radius * sinf(angle);

        glNormal3f(x / radius, 0, z / radius);
        glVertex3f(x, height * 0.5f, z);
        glVertex3f(x, -height * 0.5f, z);
    }
    glEnd();

    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0, 1, 0);
    glVertex3f(0, height * 0.5f, 0);
    for (int i = 0; i <= segments; i++) {
        float angle = (i * 2.0f * M_PI) / segments;
        glVertex3f(radius * cosf(angle), height * 0.5f, radius * sinf(angle));
    }
    glEnd();

    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0, -1, 0);
    glVertex3f(0, -height * 0.5f, 0);
    for (int i = segments; i >= 0; i--) {
        float angle = (i * 2.0f * M_PI) / segments;
        glVertex3f(radius * cosf(angle), -height * 0.5f, radius * sinf(angle));
    }
    glEnd();
}

void draw_cube_detailed(float size) {
    float s = size / 2;

    glBegin(GL_QUADS);
    glNormal3f(0, 0, 1);
    glVertex3f(-s, -s, s); glVertex3f(s, -s, s); glVertex3f(s, s, s); glVertex3f(-s, s, s);

    glNormal3f(0, 0, -1);
    glVertex3f(-s, -s, -s); glVertex3f(s, -s, -s); glVertex3f(s, s, -s); glVertex3f(-s, s, -s);

    glNormal3f(0, 1, 0);
    glVertex3f(-s, s, -s); glVertex3f(s, s, -s); glVertex3f(s, s, s); glVertex3f(-s, s, s);

    glNormal3f(0, -1, 0);
    glVertex3f(-s, -s, -s); glVertex3f(s, -s, -s); glVertex3f(s, -s, s); glVertex3f(-s, -s, s);

    glNormal3f(1, 0, 0);
    glVertex3f(s, -s, -s); glVertex3f(s, -s, s); glVertex3f(s, s, s); glVertex3f(s, s, -s);

    glNormal3f(-1, 0, 0);
    glVertex3f(-s, -s, -s); glVertex3f(-s, -s, s); glVertex3f(-s, s, s); glVertex3f(-s, s, -s);
    glEnd();
}

void draw_enemy_model(Enemy *e, int type, float anim) {
    glPushMatrix();

    float pulse = 1.0f + sinf(anim * 4.0f) * 0.05f;
    float bob = sinf(anim * 3.0f) * 0.06f;
    float gait = sinf(anim * 7.0f);

    glTranslatef(0, bob, 0);
    glScalef(e->scale * pulse, e->scale * pulse, e->scale * pulse);
    g_surface_roughness = 0.0f;
    g_surface_ridge = 0.0f;

    if (type == 0) {
        g_surface_roughness = 0.055f;
        g_surface_ridge = 0.22f;
        // ========== ULTRA ADVANCED PREDATOR BIO-BEAST ==========
        // Enable high-quality specular lighting
        glEnable(GL_COLOR_MATERIAL);
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
        
        // Main torso - multi-layered organic body with muscle definition
        glPushMatrix();
        glScalef(1.3f, 0.8f, 1.6f);
        set_material(e->color.x * 0.28f, e->color.y * 0.28f, e->color.z * 0.28f, 25.0f);
        glColor3f(e->color.x * 0.28f, e->color.y * 0.28f, e->color.z * 0.28f);
        draw_sphere_hq(0.36f, 3);
        glPopMatrix();
        
        // Muscle layer detail
        for (int layer = 0; layer < 3; layer++) {
            glPushMatrix();
            glScalef(1.28f - layer * 0.02f, 0.78f - layer * 0.01f, 1.58f - layer * 0.02f);
            set_material(e->color.x * (0.30f + layer * 0.02f), e->color.y * (0.30f + layer * 0.02f), e->color.z * (0.30f + layer * 0.02f), 35.0f);
            glColor3f(e->color.x * (0.30f + layer * 0.02f), e->color.y * (0.30f + layer * 0.02f), e->color.z * (0.30f + layer * 0.02f));
            draw_sphere_smooth(0.36f, 72 - layer * 8);
            glPopMatrix();
        }
        
        // Rib cage definition - organic exoskeleton
        for (int rib = 0; rib < 12; rib++) {
            for (int side = -1; side <= 1; side += 2) {
                float start[3] = {0.08f * side, 0.12f - rib * 0.045f, 0.15f - rib * 0.05f};
                float end[3] = {0.35f * side, 0.02f - rib * 0.045f, 0.08f - rib * 0.05f};
                set_material(e->color.x * 0.38f, e->color.y * 0.38f, e->color.z * 0.38f, 40.0f);
                glColor3f(e->color.x * 0.38f, e->color.y * 0.38f, e->color.z * 0.38f);
                draw_muscle_fiber(start, end, 0.012f, 16);
            }
        }
        
        // Neck vertebrae segments with detail
        for (int vert = 0; vert < 5; vert++) {
            glPushMatrix();
            glTranslatef(0.0f, 0.12f + vert * 0.025f, 0.28f + vert * 0.024f);
            glRotatef(-10.0f - vert * 2.0f, 1, 0, 0);
            set_material(e->color.x * 0.40f, e->color.y * 0.40f, e->color.z * 0.40f, 30.0f);
            glColor3f(e->color.x * 0.40f, e->color.y * 0.40f, e->color.z * 0.40f);
            draw_capsule(0.08f + vert * 0.004f, 0.028f, 64);
            glPopMatrix();
            
            // Vertebrae spines
            glPushMatrix();
            glTranslatef(0.0f, 0.12f + vert * 0.025f, 0.26f + vert * 0.024f);
            glRotatef(-100, 1, 0, 0);
            set_material(e->color.x * 0.48f, e->color.y * 0.48f, e->color.z * 0.48f, 50.0f);
            glColor3f(e->color.x * 0.48f, e->color.y * 0.48f, e->color.z * 0.48f);
            draw_cone(0.022f, 0.055f, 48);
            glPopMatrix();
        }

        // Head - detailed predator skull with multiple bone plates
        glPushMatrix();
        glTranslatef(0.0f, 0.26f, 0.42f);
        glRotatef(-12.0f, 1, 0, 0);
        set_material(e->color.x * 0.72f, e->color.y * 0.72f, e->color.z * 0.72f, 45.0f);
        glColor3f(e->color.x * 0.72f, e->color.y * 0.72f, e->color.z * 0.72f);
        glScalef(0.9f, 0.75f, 1.25f);
        draw_sphere_hq(0.26f, 3);
        glPopMatrix();
        
        // Skull plates overlay
        for (int plate = 0; plate < 4; plate++) {
            glPushMatrix();
            glTranslatef(0.0f, 0.30f - plate * 0.04f, 0.44f - plate * 0.05f);
            glRotatef(-12.0f, 1, 0, 0);
            set_material(e->color.x * (0.76f + plate * 0.02f), e->color.y * (0.76f + plate * 0.02f), e->color.z * (0.76f + plate * 0.02f), 55.0f);
            glColor3f(e->color.x * (0.76f + plate * 0.02f), e->color.y * (0.76f + plate * 0.02f), e->color.z * (0.76f + plate * 0.02f));
            glScalef(0.85f - plate * 0.08f, 0.7f, 1.15f - plate * 0.1f);
            draw_sphere_smooth(0.25f, 64);
            glPopMatrix();
        }
        
        // Jaw - detailed with teeth sockets
        glPushMatrix();
        glTranslatef(0.0f, 0.20f, 0.50f);
        glRotatef(-5.0f, 1, 0, 0);
        set_material(e->color.x * 0.62f, e->color.y * 0.62f, e->color.z * 0.62f, 40.0f);
        glColor3f(e->color.x * 0.62f, e->color.y * 0.62f, e->color.z * 0.62f);
        glScalef(0.78f, 0.52f, 1.1f);
        draw_sphere_smooth(0.17f, 64);
        glPopMatrix();
        
        // Teeth - sharp predator fangs
        for (int tooth = 0; tooth < 24; tooth++) {
            float angle = tooth * 15.0f;
            glPushMatrix();
            glTranslatef(0.0f, 0.20f, 0.50f);
            glRotatef(angle, 0, 0, 1);
            glTranslatef(0.12f, 0.0f, 0.04f);
            glRotatef(75, 0, 1, 0);
            set_material(0.95f, 0.92f, 0.85f, 80.0f);
            glColor3f(0.95f, 0.92f, 0.85f);
            draw_cone(0.012f, 0.045f + (tooth % 3) * 0.015f, 24);
            glPopMatrix();
        }

        // Spine ridges - organic armor plates with HIGH detail
        for (int i = 0; i < 14; i++) {
            float ridge_offset = i * 0.055f;
            float ridge_height = 0.14f - i * 0.008f;
            glPushMatrix();
            glTranslatef(0.0f, 0.24f - i * 0.020f, 0.28f - ridge_offset);
            glRotatef(-88 + i * 2, 1, 0, 0);
            set_material(e->color.x * 0.52f, e->color.y * 0.52f, e->color.z * 0.52f, 60.0f);
            glColor3f(e->color.x * 0.52f, e->color.y * 0.52f, e->color.z * 0.52f);
            draw_cone(0.09f - i * 0.005f, ridge_height, 48);
            glPopMatrix();
            
            // Ridge detail segments
            for (int seg = 0; seg < 3; seg++) {
                glPushMatrix();
                glTranslatef(0.0f, 0.24f - i * 0.020f, 0.28f - ridge_offset);
                glRotatef(-88 + i * 2, 1, 0, 0);
                glTranslatef(0, ridge_height * 0.2f * seg, 0);
                set_material(e->color.x * 0.56f, e->color.y * 0.56f, e->color.z * 0.56f, 70.0f);
                glColor3f(e->color.x * 0.56f, e->color.y * 0.56f, e->color.z * 0.56f);
                draw_torus(0.08f - i * 0.005f, 0.008f, 48, 16);
                glPopMatrix();
            }
        }
        
        // Side armor plates - layered bio-armor
        for (int side = -1; side <= 1; side += 2) {
            for (int i = 0; i < 8; i++) {
                for (int layer = 0; layer < 3; layer++) {
                    glPushMatrix();
                    glTranslatef(0.22f * side + layer * 0.012f * side, 0.10f - i * 0.035f, 0.15f - i * 0.06f);
                    glRotatef(42.0f * side, 0, 1, 0);
                    glRotatef(-22, 1, 0, 0);
                    set_material(e->color.x * (0.46f + layer * 0.03f), e->color.y * (0.46f + layer * 0.03f), e->color.z * (0.46f + layer * 0.03f), 55.0f);
                    glColor3f(e->color.x * (0.46f + layer * 0.03f), e->color.y * (0.46f + layer * 0.03f), e->color.z * (0.46f + layer * 0.03f));
                    draw_crystal(0.070f - i * 0.006f - layer * 0.008f, 8);
                    glPopMatrix();
                }
            }
        }

        // Massive curved horns with ULTRA detail
        for (int side = -1; side <= 1; side += 2) {
            // Main horn structure
            for (int segment = 0; segment < 8; segment++) {
                glPushMatrix();
                glTranslatef(0.13f * side, 0.40f, 0.30f);
                glRotatef(28.0f * side, 0, 0, 1);
                glRotatef(-62 + segment * 1.5f, 1, 0, 0);
                glTranslatef(0, segment * 0.042f, 0);
                set_material(0.94f - segment * 0.02f, 0.90f - segment * 0.02f, 0.77f - segment * 0.02f, 85.0f);
                glColor3f(0.94f - segment * 0.02f, 0.90f - segment * 0.02f, 0.77f - segment * 0.02f);
                draw_capsule(0.032f - segment * 0.003f, 0.048f, 72);
                glPopMatrix();
            }
            
            // Horn ridges - extremely detailed
            for (int r = 0; r < 18; r++) {
                glPushMatrix();
                glTranslatef(0.13f * side, 0.40f, 0.30f);
                glRotatef(28.0f * side, 0, 0, 1);
                glRotatef(-62, 1, 0, 0);
                glTranslatef(0, 0.025f + r * 0.019f, 0);
                set_material(0.88f, 0.85f, 0.72f, 90.0f);
                glColor3f(0.88f, 0.85f, 0.72f);
                draw_torus(0.031f - r * 0.001f, 0.006f, 48, 16);
                glPopMatrix();
            }
            
            // Horn tip spike
            glPushMatrix();
            glTranslatef(0.13f * side, 0.40f, 0.30f);
            glRotatef(28.0f * side, 0, 0, 1);
            glRotatef(-50, 1, 0, 0);
            glTranslatef(0, 0.34f, 0);
            set_material(0.98f, 0.95f, 0.88f, 100.0f);
            glColor3f(0.98f, 0.95f, 0.88f);
            draw_cone(0.018f, 0.085f, 64);
            glPopMatrix();
        }
        
        // Secondary head horns - intricate detail
        for (int side = -1; side <= 1; side += 2) {
            glPushMatrix();
            glTranslatef(0.09f * side, 0.38f, 0.38f);
            glRotatef(16.0f * side, 0, 0, 1);
            glRotatef(-52, 1, 0, 0);
            set_material(0.90f, 0.86f, 0.74f, 80.0f);
            glColor3f(0.90f, 0.86f, 0.74f);
            draw_capsule(0.024f, 0.22f, 64);
            glPopMatrix();
            
            // Secondary horn ridges
            for (int r = 0; r < 8; r++) {
                glPushMatrix();
                glTranslatef(0.09f * side, 0.38f, 0.38f);
                glRotatef(16.0f * side, 0, 0, 1);
                glRotatef(-52, 1, 0, 0);
                glTranslatef(0, 0.02f + r * 0.024f, 0);
                set_material(0.86f, 0.83f, 0.71f, 85.0f);
                glColor3f(0.86f, 0.83f, 0.71f);
                draw_torus(0.024f, 0.005f, 32, 12);
                glPopMatrix();
            }
        }

        // Four ULTRA detailed legs with realistic joints and muscle definition
        for (int i = 0; i < 4; i++) {
            int side = (i % 2 == 0) ? -1 : 1;
            float front = (i < 2) ? 0.22f : -0.22f;
            float leg_angle = side * (10.0f + 28.0f * gait);
            
            // Hip socket joint
            glPushMatrix();
            glTranslatef(0.26f * side, -0.04f, front);
            set_material(e->color.x * 0.42f, e->color.y * 0.42f, e->color.z * 0.42f, 50.0f);
            glColor3f(e->color.x * 0.42f, e->color.y * 0.42f, e->color.z * 0.42f);
            draw_sphere_hq(0.072f, 2);
            glPopMatrix();
            
            // Upper leg (thigh) - multi-segment muscle groups
            for (int seg = 0; seg < 4; seg++) {
                glPushMatrix();
                glTranslatef(0.26f * side, -0.06f - seg * 0.048f, front);
                glRotatef(leg_angle * 0.65f, 0, 0, 1);
                set_material(e->color.x * (0.54f - seg * 0.01f), e->color.y * (0.54f - seg * 0.01f), e->color.z * (0.54f - seg * 0.01f), 45.0f);
                glColor3f(e->color.x * (0.54f - seg * 0.01f), e->color.y * (0.54f - seg * 0.01f), e->color.z * (0.54f - seg * 0.01f));
                draw_capsule(0.062f - seg * 0.003f, 0.052f, 80);
                glPopMatrix();
            }
            
            // Thigh armor plating
            for (int plate = 0; plate < 3; plate++) {
                glPushMatrix();
                glTranslatef(0.26f * side, -0.10f - plate * 0.045f, front + 0.05f);
                glRotatef(leg_angle * 0.65f, 0, 0, 1);
                set_material(e->color.x * 0.48f, e->color.y * 0.48f, e->color.z * 0.48f, 65.0f);
                glColor3f(e->color.x * 0.48f, e->color.y * 0.48f, e->color.z * 0.48f);
                glScalef(1.4f, 0.8f, 1.2f);
                draw_crystal(0.042f, 6);
                glPopMatrix();
            }
            
            // Knee joint - complex articulation
            glPushMatrix();
            glTranslatef(0.26f * side, -0.24f, front);
            set_material(e->color.x * 0.45f, e->color.y * 0.45f, e->color.z * 0.45f, 55.0f);
            glColor3f(e->color.x * 0.45f, e->color.y * 0.45f, e->color.z * 0.45f);
            draw_sphere_hq(0.068f, 2);
            glPopMatrix();
            
            // Knee cap armor
            glPushMatrix();
            glTranslatef(0.26f * side, -0.24f, front + 0.06f);
            set_material(e->color.x * 0.52f, e->color.y * 0.52f, e->color.z * 0.52f, 70.0f);
            glColor3f(e->color.x * 0.52f, e->color.y * 0.52f, e->color.z * 0.52f);
            glScalef(1.5f, 1.2f, 0.8f);
            draw_crystal(0.050f, 8);
            glPopMatrix();
            
            // Lower leg (shin) - segmented muscle structure
            for (int seg = 0; seg < 5; seg++) {
                glPushMatrix();
                glTranslatef(0.26f * side, -0.28f - seg * 0.042f, front + 0.015f);
                glRotatef(-leg_angle * 0.38f, 0, 0, 1);
                glRotatef(-6, 1, 0, 0);
                set_material(e->color.x * (0.58f - seg * 0.012f), e->color.y * (0.58f - seg * 0.012f), e->color.z * (0.58f - seg * 0.012f), 48.0f);
                glColor3f(e->color.x * (0.58f - seg * 0.012f), e->color.y * (0.58f - seg * 0.012f), e->color.z * (0.58f - seg * 0.012f));
                draw_capsule(0.056f - seg * 0.004f, 0.045f, 80);
                glPopMatrix();
            }
            
            // Ankle joint
            glPushMatrix();
            glTranslatef(0.26f * side, -0.48f, front + 0.02f);
            set_material(e->color.x * 0.40f, e->color.y * 0.40f, e->color.z * 0.40f, 52.0f);
            glColor3f(e->color.x * 0.40f, e->color.y * 0.40f, e->color.z * 0.40f);
            draw_sphere_hq(0.058f, 2);
            glPopMatrix();
            
            // Foot base - organic pad
            glPushMatrix();
            glTranslatef(0.26f * side, -0.52f, front + 0.06f);
            set_material(e->color.x * 0.46f, e->color.y * 0.46f, e->color.z * 0.46f, 40.0f);
            glColor3f(e->color.x * 0.46f, e->color.y * 0.46f, e->color.z * 0.46f);
            glScalef(1.35f, 0.65f, 2.0f);
            draw_sphere_hq(0.072f, 2);
            glPopMatrix();
            
            // Toe claws - sharp and detailed
            for (int t = 0; t < 4; t++) {
                glPushMatrix();
                glTranslatef(0.26f * side + (t - 1.5f) * 0.028f, -0.54f, front + 0.12f);
                glRotatef(85, 1, 0, 0);
                set_material(0.92f, 0.88f, 0.80f, 95.0f);
                glColor3f(0.92f, 0.88f, 0.80f);
                draw_cone(0.018f, 0.095f + (t % 2) * 0.020f, 48);
                glPopMatrix();
                
                // Claw ridges
                for (int r = 0; r < 4; r++) {
                    glPushMatrix();
                    glTranslatef(0.26f * side + (t - 1.5f) * 0.028f, -0.54f, front + 0.12f);
                    glRotatef(85, 1, 0, 0);
                    glTranslatef(0, 0.018f + r * 0.018f, 0);
                    set_material(0.88f, 0.85f, 0.77f, 90.0f);
                    glColor3f(0.88f, 0.85f, 0.77f);
                    draw_torus(0.018f, 0.003f, 24, 8);
                    glPopMatrix();
                }
            }
            
            // Back claw/spur
            glPushMatrix();
            glTranslatef(0.26f * side, -0.54f, front - 0.04f);
            glRotatef(-95, 1, 0, 0);
            set_material(0.90f, 0.86f, 0.78f, 92.0f);
            glColor3f(0.90f, 0.86f, 0.78f);
            draw_cone(0.015f, 0.065f, 32);
            glPopMatrix();
        }

        // ULTRA detailed glowing eyes with lens effect
        for (int eye = 0; eye < 2; eye++) {
            float eye_x = (eye == 0) ? 0.10f : -0.10f;
            
            // Eye socket
            glPushMatrix();
            glTranslatef(eye_x, 0.29f, 0.50f);
            set_material(e->color.x * 0.65f, e->color.y * 0.65f, e->color.z * 0.65f, 50.0f);
            glColor3f(e->color.x * 0.65f, e->color.y * 0.65f, e->color.z * 0.65f);
            draw_sphere_smooth(0.062f, 64);
            glPopMatrix();
            
            // Eye core - intense glow
            glPushMatrix();
            glTranslatef(eye_x, 0.29f, 0.52f);
            set_material(1.0f, 0.18f + 0.18f * sinf(anim * 12.0f), 0.14f, 100.0f);
            glColor3f(1.0f, 0.18f + 0.18f * sinf(anim * 12.0f), 0.14f);
            draw_sphere_hq(0.052f, 2);
            glPopMatrix();
            
            // Eye glow layers
            for (int layer = 0; layer < 4; layer++) {
                glPushMatrix();
                glTranslatef(eye_x, 0.29f, 0.52f);
                float glow_phase = sinf(anim * 12.0f + layer * 0.5f);
                glDisable(GL_LIGHTING);
                glColor4f(0.96f, 0.22f + 0.20f * glow_phase, 0.16f, 0.45f - layer * 0.1f);
                draw_sphere_smooth(0.052f + layer * 0.012f, 48 - layer * 8);
                glEnable(GL_LIGHTING);
                glPopMatrix();
            }
        }

        // Bioluminescent chest core - ULTRA enhanced
        glPushMatrix();
        glTranslatef(0.0f, 0.08f, 0.42f);
        set_material(0.98f, 0.32f + 0.26f * sinf(anim * 9.0f), 0.24f, 90.0f);
        glColor3f(0.98f, 0.32f + 0.26f * sinf(anim * 9.0f), 0.24f);
        draw_sphere_hq(0.105f, 3);
        glPopMatrix();
        
        // Chest glow with pulsing energy shells
        glDisable(GL_LIGHTING);
        for (int layer = 0; layer < 6; layer++) {
            glPushMatrix();
            glTranslatef(0.0f, 0.08f, 0.42f);
            float layer_glow = sinf(anim * 9.0f + layer * 0.4f);
            glColor4f(0.94f, 0.26f + 0.22f * layer_glow, 0.20f, 0.55f - layer * 0.08f);
            draw_sphere_smooth(0.105f + layer * 0.018f, 56 - layer * 6);
            glPopMatrix();
        }
        glEnable(GL_LIGHTING);
        
        // Energy veins radiating from chest
        for (int vein = 0; vein < 16; vein++) {
            float angle = vein * 22.5f;
            float start[3] = {0.0f, 0.08f, 0.42f};
            float end[3] = {
                cosf(angle * M_PI / 180.0f) * 0.28f,
                0.08f + sinf((angle + 45.0f) * M_PI / 180.0f) * 0.15f,
                0.35f + sinf(angle * M_PI / 180.0f) * 0.08f
            };
            glDisable(GL_LIGHTING);
            glColor4f(0.90f, 0.30f + 0.15f * sinf(anim * 9.0f + vein * 0.3f), 0.22f, 0.65f);
            draw_muscle_fiber(start, end, 0.008f, 12);
            glEnable(GL_LIGHTING);
        }
        
        // Tail segments - highly articulated
        float tail_curl = sinf(anim * 2.5f) * 0.18f;
        for (int t = 0; t < 12; t++) {
            glPushMatrix();
            glTranslatef(0.0f, -0.06f - t * 0.015f, -0.28f - t * 0.08f);
            glRotatef(tail_curl * (12 - t) * 0.8f, 1, 0, 0);
            glRotatef(sinf(anim * 3.5f + t * 0.4f) * 8.0f, 0, 1, 0);
            set_material(e->color.x * (0.58f - t * 0.025f), e->color.y * (0.58f - t * 0.025f), e->color.z * (0.58f - t * 0.025f), 45.0f);
            glColor3f(e->color.x * (0.58f - t * 0.025f), e->color.y * (0.58f - t * 0.025f), e->color.z * (0.58f - t * 0.025f));
            draw_capsule(0.09f - t * 0.006f, 0.075f, 72);
            glPopMatrix();
            
            // Tail ridges
            for (int ridge = 0; ridge < 2; ridge++) {
                glPushMatrix();
                glTranslatef(0.0f, -0.06f - t * 0.015f, -0.30f - t * 0.08f + ridge * 0.035f);
                glRotatef(tail_curl * (12 - t) * 0.8f, 1, 0, 0);
                glRotatef(-90, 1, 0, 0);
                set_material(e->color.x * 0.50f, e->color.y * 0.50f, e->color.z * 0.50f, 60.0f);
                glColor3f(e->color.x * 0.50f, e->color.y * 0.50f, e->color.z * 0.50f);
                draw_cone(0.035f - t * 0.002f, 0.055f, 32);
                glPopMatrix();
            }
        }
        
        // Tail stinger
        glPushMatrix();
        glTranslatef(0.0f, -0.20f, -1.20f);
        glRotatef(tail_curl * 2.0f, 1, 0, 0);
        set_material(0.88f, 0.45f, 0.92f, 95.0f);
        glColor3f(0.88f, 0.45f, 0.92f);
        draw_cone(0.028f, 0.145f, 64);
        glPopMatrix();
        
        glDisable(GL_COLOR_MATERIAL);
    } else if (type == 1) {
        g_surface_roughness = 0.028f;
        g_surface_ridge = 0.12f;
        // ========== ULTRA DETAILED ARCANE CONSTRUCT ==========
        // Central core - multi-layered crystalline structure
        glPushMatrix();
        glRotatef(anim * 25.0f, 0, 1, 0);
        glColor3f(e->color.x * 0.28f, e->color.y * 0.28f, e->color.z * 0.28f);
        draw_crystal(0.35f, 8);
        glPopMatrix();
        
        // Inner energy core
        glPushMatrix();
        glRotatef(-anim * 35.0f, 0, 1, 0);
        glColor3f(0.15f, 0.85f, 1.0f);
        draw_sphere_smooth(0.24f, 64);
        glPopMatrix();
        glPushMatrix();
        glDisable(GL_LIGHTING);
        draw_energy_shell(0.245f, 3, anim * 1.2f);
        glEnable(GL_LIGHTING);
        glPopMatrix();
        
        // Energy pulse layers
        for (int layer = 0; layer < 5; layer++) {
            glPushMatrix();
            float pulse_phase = sinf(anim * 6.0f + layer * 0.6f) * 0.5f + 0.5f;
            glRotatef(-anim * 35.0f + layer * 15.0f, 0, 1, 0);
            glColor3f(0.12f + pulse_phase * 0.15f, 0.75f + pulse_phase * 0.2f, 0.92f + pulse_phase * 0.08f);
            draw_sphere_smooth(0.24f + layer * 0.02f, 48);
            glPopMatrix();
        }
        
        // Outer geometric shell - hexagonal segments
        for (int seg = 0; seg < 6; seg++) {
            glPushMatrix();
            glRotatef(seg * 60.0f + anim * 15.0f, 0, 1, 0);
            glTranslatef(0.0f, 0.0f, 0.42f);
            glColor3f(e->color.x * 0.42f, e->color.y * 0.42f, e->color.z * 0.42f);
            glScalef(1.0f, 1.8f, 0.3f);
            draw_hexagonal_prism(0.15f, 0.65f, 2);
            glPopMatrix();
        }

        // Floating halo rings - multiple layers
        for (int ring = 0; ring < 4; ring++) {
            glPushMatrix();
            glTranslatef(0.0f, 0.65f - ring * 0.35f, 0.0f);
            glRotatef(anim * (80.0f + ring * 20.0f), 0, 1, 0);
            float ring_phase = sinf(anim * 5.0f + ring);
            glColor3f(0.18f + ring_phase * 0.12f, 0.88f + ring_phase * 0.1f, 0.98f);
            draw_torus(0.35f - ring * 0.02f, 0.025f, 72, 24);
            glPopMatrix();
        }
        
        // Perpendicular energy rings
        for (int ring = 0; ring < 3; ring++) {
            glPushMatrix();
            glRotatef(-anim * (95.0f + ring * 15.0f), 1, 0, 0);
            glColor3f(0.22f, 0.92f, 1.0f);
            draw_torus(0.42f + ring * 0.06f, 0.018f, 64, 20);
            glPopMatrix();
        }

        // Central pillar with detail segments
        for (int seg = 0; seg < 9; seg++) {
            glPushMatrix();
            glTranslatef(0.0f, 0.35f - seg * 0.085f, 0.0f);
            glColor3f(0.22f + seg * 0.025f, 0.72f + seg * 0.015f, 0.88f + seg * 0.01f);
            draw_cylinder(0.075f - seg * 0.004f, 0.09f, 48);
            glPopMatrix();
        }
        
        // Pillar connection nodes
        for (int seg = 0; seg < 8; seg++) {
            glPushMatrix();
            glTranslatef(0.0f, 0.35f - seg * 0.085f, 0.0f);
            glColor3f(0.28f, 0.85f, 0.98f);
            draw_sphere_smooth(0.082f, 32);
            glPopMatrix();
        }

        // Orbiting rune cubes - outer ring
        for (int i = 0; i < 18; i++) {
            glPushMatrix();
            glRotatef(i * 20.0f + anim * 65.0f, 0, 1, 0);
            glTranslatef(0.78f, 0.22f * sinf(anim * 5.0f + i * 0.3f), 0.0f);
            glRotatef(anim * 240.0f + i * 35.0f, 1, 1, 0);
            glColor3f(0.22f, 0.98f, 1.0f);
            glScalef(1.0f, 2.2f, 1.0f);
            draw_crystal(0.055f, 6);
            glPopMatrix();
        }
        
        // Orbiting rune cubes - middle ring
        for (int i = 0; i < 12; i++) {
            glPushMatrix();
            glRotatef(i * 30.0f - anim * 85.0f, 0, 1, 0);
            glTranslatef(0.58f, 0.18f * sinf(anim * 6.0f + i * 0.5f), 0.0f);
            glRotatef(-anim * 180.0f + i * 45.0f, 0, 1, 1);
            glColor3f(0.28f, 1.0f, 0.98f);
            draw_hexagonal_prism(0.045f, 0.12f, 2);
            glPopMatrix();
        }

        // Inner rune nodes - complex geometry
        for (int i = 0; i < 8; i++) {
            glPushMatrix();
            glRotatef(i * 45.0f - anim * 55.0f, 0, 1, 0);
            glTranslatef(0.45f, -0.22f + 0.08f * sinf(anim * 7.0f + i), 0.0f);
            glColor3f(0.32f, 1.0f, 0.92f);
            draw_torus(0.055f, 0.022f, 32, 16);
            glPopMatrix();
            
            // Node core
            glPushMatrix();
            glRotatef(i * 45.0f - anim * 55.0f, 0, 1, 0);
            glTranslatef(0.45f, -0.22f + 0.08f * sinf(anim * 7.0f + i), 0.0f);
            glColor3f(0.82f, 1.0f, 0.98f);
            draw_sphere_smooth(0.038f, 24);
            glPopMatrix();
        }
        
        // Arcane symbols - floating geometric patterns
        for (int symbol = 0; symbol < 6; symbol++) {
            glPushMatrix();
            glRotatef(symbol * 60.0f + anim * 35.0f, 0, 1, 0);
            glTranslatef(0.0f, 0.0f, 0.65f);
            glRotatef(90, 0, 1, 0);
            glRotatef(anim * 120.0f, 0, 0, 1);
            glColor3f(0.35f, 0.95f, 1.0f);
            draw_torus(0.08f, 0.015f, 48, 16);
            glPopMatrix();
        }
        
        // Energy tendrils connecting core to outer shell
        for (int tendril = 0; tendril < 12; tendril++) {
            glPushMatrix();
            glRotatef(tendril * 30.0f, 0, 1, 0);
            glTranslatef(0.0f, 0.0f, 0.25f);
            glRotatef(sinf(anim * 4.0f + tendril) * 15.0f, 1, 0, 0);
            glColor3f(0.25f, 0.88f, 0.98f);
            draw_capsule(0.012f, 0.18f, 24);
            glPopMatrix();
        }
        
        // Bottom foundation crystals
        for (int crystal = 0; crystal < 8; crystal++) {
            glPushMatrix();
            glRotatef(crystal * 45.0f, 0, 1, 0);
            glTranslatef(0.28f, -0.45f, 0.0f);
            glRotatef(180, 1, 0, 0);
            glColor3f(e->color.x * 0.55f, e->color.y * 0.55f, e->color.z * 0.55f);
            draw_crystal(0.08f, 6);
            glPopMatrix();
        }
    } else {
        g_surface_roughness = 0.010f;
        g_surface_ridge = 0.05f;
        // ========== ULTRA DETAILED HEAVY MECH ==========
        // Main torso chassis - detailed mechanical body
        glPushMatrix();
        glScalef(1.4f, 1.1f, 0.95f);
        glColor3f(e->color.x * 0.28f, e->color.y * 0.28f, e->color.z * 0.28f);
        draw_cube_detailed(0.48f);
        glPopMatrix();
        
        // Torso panel lines - mechanical detail
        for (int panel = 0; panel < 5; panel++) {
            glPushMatrix();
            glTranslatef(0.0f, 0.18f - panel * 0.09f, 0.46f);
            glColor3f(e->color.x * 0.22f, e->color.y * 0.22f, e->color.z * 0.22f);
            glScalef(2.6f, 0.15f, 0.08f);
            draw_cube_detailed(0.05f);
            glPopMatrix();
        }

        // Front armor plating - layered
        for (int layer = 0; layer < 4; layer++) {
            glPushMatrix();
            glTranslatef(0.0f, 0.12f - layer * 0.08f, 0.42f + layer * 0.025f);
            glColor3f(e->color.x * (0.48f + layer * 0.04f), e->color.y * (0.48f + layer * 0.04f), e->color.z * (0.48f + layer * 0.04f));
            glScalef(2.2f - layer * 0.15f, 1.1f - layer * 0.08f, 0.5f);
            draw_cube_detailed(0.11f - layer * 0.015f);
            glPopMatrix();
        }
        
        // Chest reactor core
        glPushMatrix();
        glTranslatef(0.0f, 0.08f, 0.52f);
        glColor3f(0.98f, 0.42f + 0.28f * sinf(anim * 11.0f), 0.22f);
        draw_hexagonal_prism(0.12f, 0.08f, 2);
        glPopMatrix();
        
        // Reactor glow rings
        for (int ring = 0; ring < 5; ring++) {
            glPushMatrix();
            glTranslatef(0.0f, 0.08f, 0.52f);
            glRotatef(90, 0, 1, 0);
            float glow_phase = sinf(anim * 11.0f + ring * 0.5f);
            glColor3f(0.92f, 0.35f + 0.22f * glow_phase, 0.18f);
            draw_torus(0.12f + ring * 0.015f, 0.008f, 48, 12);
            glPopMatrix();
        }

        // Head/cockpit assembly
        glPushMatrix();
        glTranslatef(0.0f, 0.42f, 0.08f);
        glColor3f(e->color.x * 0.52f, e->color.y * 0.52f, e->color.z * 0.52f);
        glScalef(1.2f, 0.85f, 1.0f);
        draw_sphere_smooth(0.22f, 64);
        glPopMatrix();
        
        // Cockpit visor
        glPushMatrix();
        glTranslatef(0.0f, 0.38f, 0.26f);
        glColor3f(1.0f, 0.42f + 0.32f * sinf(anim * 10.0f), 0.22f);
        glScalef(2.2f, 0.8f, 0.4f);
        draw_cube_detailed(0.09f);
        glPopMatrix();
        
        // Visor segments
        for (int seg = 0; seg < 3; seg++) {
            glPushMatrix();
            glTranslatef((seg - 1) * 0.12f, 0.38f, 0.28f);
            glColor3f(0.95f, 0.38f + 0.28f * sinf(anim * 10.0f + seg), 0.18f);
            glScalef(0.6f, 0.6f, 0.3f);
            draw_cube_detailed(0.08f);
            glPopMatrix();
        }
        
        // Head armor panels
        for (int side = -1; side <= 1; side += 2) {
            glPushMatrix();
            glTranslatef(0.18f * side, 0.42f, 0.05f);
            glColor3f(e->color.x * 0.58f, e->color.y * 0.58f, e->color.z * 0.58f);
            glScalef(0.5f, 1.1f, 0.9f);
            draw_cube_detailed(0.12f);
            glPopMatrix();
        }

        // Shoulder assemblies - complex mechanical joints
        for (int side = -1; side <= 1; side += 2) {
            // Shoulder armor
            glPushMatrix();
            glTranslatef(0.42f * side, 0.18f, 0.0f);
            glColor3f(e->color.x * 0.42f, e->color.y * 0.42f, e->color.z * 0.42f);
            glScalef(1.5f, 1.0f, 1.0f);
            draw_cube_detailed(0.22f);
            glPopMatrix();
            
            // Shoulder joint sphere
            glPushMatrix();
            glTranslatef(0.48f * side, 0.15f, 0.0f);
            glColor3f(e->color.x * 0.38f, e->color.y * 0.38f, e->color.z * 0.38f);
            draw_sphere_smooth(0.11f, 48);
            glPopMatrix();
            glPushMatrix();
            glTranslatef(0.48f * side, 0.15f, 0.0f);
            glRotatef(anim * 70.0f * side, 1, 0, 0);
            glColor3f(0.25f, 0.25f, 0.28f);
            draw_gear(0.065f, 0.10f, 0.03f, 14);
            glPopMatrix();
            
            // Shoulder pistons
            for (int piston = 0; piston < 3; piston++) {
                glPushMatrix();
                glTranslatef(0.38f * side, 0.22f - piston * 0.08f, -0.05f + piston * 0.05f);
                glRotatef(90, 0, 0, 1);
                glColor3f(0.28f, 0.28f, 0.32f);
                draw_cylinder(0.022f, 0.14f, 24);
                glPopMatrix();
            }

            // Upper arm
            glPushMatrix();
            glTranslatef(0.58f * side, 0.08f, 0.0f);
            glRotatef(12 * side, 0, 1, 0);
            glColor3f(e->color.x * 0.52f, e->color.y * 0.52f, e->color.z * 0.52f);
            draw_capsule(0.092f, 0.38f, 64);
            glPopMatrix();
            
            // Arm armor segments
            for (int seg = 0; seg < 4; seg++) {
                glPushMatrix();
                glTranslatef(0.58f * side, 0.08f - seg * 0.08f, 0.0f);
                glColor3f(e->color.x * 0.48f, e->color.y * 0.48f, e->color.z * 0.48f);
                draw_torus(0.092f, 0.018f, 32, 16);
                glPopMatrix();
            }
            
            // Elbow joint
            glPushMatrix();
            glTranslatef(0.58f * side, -0.14f, 0.02f);
            glColor3f(e->color.x * 0.35f, e->color.y * 0.35f, e->color.z * 0.35f);
            draw_sphere_smooth(0.095f, 48);
            glPopMatrix();

            // Forearm with weapon mount
            glPushMatrix();
            glTranslatef(0.58f * side, -0.28f, 0.05f);
            glRotatef(-8, 1, 0, 0);
            glColor3f(e->color.x * 0.58f, e->color.y * 0.58f, e->color.z * 0.58f);
            draw_capsule(0.085f, 0.32f, 64);
            glPopMatrix();
            
            // Weapon barrel
            glPushMatrix();
            glTranslatef(0.58f * side, -0.38f, 0.12f);
            glRotatef(90, 1, 0, 0);
            glColor3f(0.26f, 0.26f, 0.30f);
            draw_cylinder(0.052f, 0.28f, 48);
            glPopMatrix();
            
            // Weapon muzzle
            glPushMatrix();
            glTranslatef(0.58f * side, -0.38f, 0.28f);
            glRotatef(90, 1, 0, 0);
            glColor3f(0.32f, 0.32f, 0.36f);
            draw_cylinder(0.065f, 0.08f, 48);
            glPopMatrix();
            
            // Barrel cooling vents
            for (int vent = 0; vent < 8; vent++) {
                glPushMatrix();
                glTranslatef(0.58f * side, -0.38f, 0.12f + vent * 0.028f);
                glRotatef(90, 1, 0, 0);
                glColor3f(0.18f, 0.18f, 0.22f);
                draw_torus(0.052f, 0.006f, 32, 8);
                glPopMatrix();
            }
        }

        // Leg assemblies - detailed mechanical legs
        for (int side = -1; side <= 1; side += 2) {
            float leg_sway = side * (12.0f * gait);
            
            // Hip joint
            glPushMatrix();
            glTranslatef(0.20f * side, -0.24f, 0.0f);
            glColor3f(e->color.x * 0.38f, e->color.y * 0.38f, e->color.z * 0.38f);
            draw_sphere_smooth(0.11f, 48);
            glPopMatrix();
            
            // Upper leg (thigh)
            glPushMatrix();
            glTranslatef(0.20f * side, -0.38f, 0.0f);
            glRotatef(leg_sway * 0.6f, 1, 0, 0);
            glColor3f(e->color.x * 0.46f, e->color.y * 0.46f, e->color.z * 0.46f);
            draw_capsule(0.098f, 0.32f, 64);
            glPopMatrix();
            
            // Thigh armor plates
            for (int plate = 0; plate < 3; plate++) {
                glPushMatrix();
                glTranslatef(0.20f * side, -0.30f - plate * 0.08f, 0.08f);
                glColor3f(e->color.x * 0.52f, e->color.y * 0.52f, e->color.z * 0.52f);
                glScalef(1.8f, 0.6f, 0.8f);
                draw_cube_detailed(0.065f);
                glPopMatrix();
            }
            
            // Knee joint
            glPushMatrix();
            glTranslatef(0.20f * side, -0.56f, 0.0f);
            glColor3f(e->color.x * 0.34f, e->color.y * 0.34f, e->color.z * 0.34f);
            draw_sphere_smooth(0.105f, 48);
            glPopMatrix();
            
            // Knee hydraulics
            for (int hyd = 0; hyd < 2; hyd++) {
                glPushMatrix();
                glTranslatef(0.20f * side + (hyd - 0.5f) * 0.08f, -0.56f, 0.06f);
                glRotatef(-25, 1, 0, 0);
                glColor3f(0.24f, 0.24f, 0.28f);
                draw_cylinder(0.018f, 0.12f, 24);
                glPopMatrix();
            }
            
            // Lower leg (shin)
            glPushMatrix();
            glTranslatef(0.20f * side, -0.72f, 0.02f);
            glRotatef(-leg_sway * 0.4f, 1, 0, 0);
            glColor3f(e->color.x * 0.50f, e->color.y * 0.50f, e->color.z * 0.50f);
            draw_capsule(0.092f, 0.35f, 64);
            glPopMatrix();
            
            // Shin armor
            glPushMatrix();
            glTranslatef(0.20f * side, -0.72f, 0.10f);
            glColor3f(e->color.x * 0.56f, e->color.y * 0.56f, e->color.z * 0.56f);
            glScalef(1.6f, 3.2f, 0.6f);
            draw_cube_detailed(0.065f);
            glPopMatrix();
            
            // Ankle joint
            glPushMatrix();
            glTranslatef(0.20f * side, -0.90f, 0.02f);
            glColor3f(e->color.x * 0.32f, e->color.y * 0.32f, e->color.z * 0.32f);
            draw_sphere_smooth(0.088f, 48);
            glPopMatrix();
            
            // Foot platform
            glPushMatrix();
            glTranslatef(0.20f * side, -0.96f, 0.08f);
            glColor3f(e->color.x * 0.54f, e->color.y * 0.54f, e->color.z * 0.54f);
            glScalef(1.8f, 0.5f, 2.4f);
            draw_cube_detailed(0.12f);
            glPopMatrix();
            
            // Foot treads
            for (int tread = 0; tread < 5; tread++) {
                glPushMatrix();
                glTranslatef(0.20f * side, -0.98f, 0.16f - tread * 0.06f);
                glColor3f(0.18f, 0.18f, 0.20f);
                glScalef(1.6f, 0.2f, 0.4f);
                draw_cube_detailed(0.11f);
                glPopMatrix();
            }
        }

        // Back power unit
        glPushMatrix();
        glTranslatef(0.0f, 0.12f, -0.38f);
        glColor3f(e->color.x * 0.35f, e->color.y * 0.35f, e->color.z * 0.35f);
        glScalef(1.1f, 1.2f, 0.8f);
        draw_cube_detailed(0.28f);
        glPopMatrix();
        glPushMatrix();
        glTranslatef(0.0f, 0.12f, -0.44f);
        glColor3f(0.22f, 0.72f, 0.95f);
        draw_icosphere(0.075f, 0);
        glPopMatrix();
        
        // Exhaust vents
        for (int vent = 0; vent < 4; vent++) {
            glPushMatrix();
            glTranslatef((vent - 1.5f) * 0.12f, 0.28f, -0.48f);
            glColor3f(0.3f, 0.88f, 1.0f);
            draw_cylinder(0.038f, 0.12f, 32);
            glPopMatrix();
            
            // Vent glow
            glPushMatrix();
            glTranslatef((vent - 1.5f) * 0.12f, 0.28f, -0.48f);
            float vent_pulse = sinf(anim * 8.0f + vent * 0.7f);
            glColor3f(0.45f + vent_pulse * 0.25f, 0.82f + vent_pulse * 0.15f, 0.95f);
            draw_cylinder(0.042f, 0.10f, 24);
            glPopMatrix();
        }

        // Head antennae
        for (int side = -1; side <= 1; side += 2) {
            glPushMatrix();
            glTranslatef(0.12f * side, 0.58f, -0.04f);
            glRotatef(-82, 1, 0, 0);
            glColor3f(0.78f, 0.78f, 0.84f);
            draw_capsule(0.015f, 0.22f, 24);
            glPopMatrix();
            
            // Antenna tip
            glPushMatrix();
            glTranslatef(0.12f * side, 0.68f, -0.02f);
            glColor3f(0.95f, 0.35f + 0.25f * sinf(anim * 15.0f), 0.25f);
            draw_sphere_smooth(0.025f, 24);
            glPopMatrix();
        }
    }
    g_surface_roughness = 0.0f;
    g_surface_ridge = 0.0f;

    if (e->elite) {
        glDisable(GL_LIGHTING);
        glColor4f(0.85f, 0.45f, 1.0f, 0.32f);
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 28; i++) {
            float a = (i / 28.0f) * 2.0f * M_PI + anim * 0.8f;
            float x = cosf(a), z = sinf(a);
            glVertex3f(x * 0.50f, 0.80f, z * 0.50f);
            glVertex3f(x * 0.62f, 0.85f, z * 0.62f);
        }
        glEnd();
        glEnable(GL_LIGHTING);
    }

    glPopMatrix();
}
