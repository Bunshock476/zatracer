#pragma once

#include <cglm/cglm.h>

typedef struct Ray {
    vec3 orig;
    vec3 dir;
} Ray;

void ray_at(Ray* ray, float t, vec3 out);
