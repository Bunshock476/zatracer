#pragma once

#include <stdio.h>
#include <stdint.h>

#include <cglm/cglm.h>

#include "objects.h"
#include "window.h"

typedef struct Camera {
    float aspect_ratio;
    int image_width;
    int image_height;
    vec3 center;
    vec3 pixel00_loc;
    vec3 pixel_delta_u;
    vec3 pixel_delta_v;
    int samples_per_pixel;
    float pixel_samples_scale;
    int max_depth;
    float vfov;
    vec3 look_from;
    vec3 look_at;
    vec3 vup;
    vec3 u;
    vec3 v;
    vec3 w;
    float defocus_angle;
    float focus_dist;
    vec3 defocus_disk_u;
    vec3 defocus_disk_v;
} Camera;

void camera_init(
    Camera* camera,
    int image_width,
    float aspect_ratio,
    int samples_per_pixel,
    int max_depth,
    float vfov,
    vec3 look_from,
    vec3 look_at,
    vec3 vup,
    float defocus_angle,
    float focus_dist
);

void camera_render(Camera* camera, SphereList* sl, RenderBuffer* rb);
