#pragma once

#include <stdlib.h>
#include <math.h>

#include <cglm/cglm.h>

void init_thread_rng(unsigned int seed);

float randf(float min, float max);

inline void vec3_random(float min, float max, vec3 out) {
    out[0] = randf(min, max);
    out[1] = randf(min, max);
    out[2] = randf(min, max);
}

inline void random_unit_vector(vec3 out) {
    // Marsaglia's method - fewer iterations on average
    float x, y, s;
    do {
        x = randf(-1.0f, 1.0f);
        y = randf(-1.0f, 1.0f);
        s = x*x + y*y;
    } while (s >= 1.0f);
    
    float z = randf(-1.0f, 1.0f);
    float k = sqrtf((1.0f - s) / (s + z*z));
    
    out[0] = x * k;
    out[1] = y * k;
    out[2] = z * k;
}

inline void random_in_unit_disk(vec3 out) {
    float r = sqrtf(randf(0.0f, 1.0f));
    float theta = randf(0.0f, 2.0f * GLM_PIf);
    out[0] = r * cosf(theta);
    out[1] = r * sinf(theta);
    out[2] = 0.0f;
}

inline void random_on_hemisphere(vec3 normal, vec3 out) {
    random_unit_vector(out);
    // Use sign bit trick instead of branch
    float dot = glm_vec3_dot(out, normal);
    if (dot < 0.0f) {
        glm_vec3_negate(out);
    }
}

inline bool vec3_near_zero(vec3 v) {
    float s = 1e-8f;
    return (fabsf(v[0]) < s) & (fabsf(v[1]) < s) & (fabsf(v[2]) < s);
}

inline void reflect(vec3 v, vec3 n, vec3 out) {
    float dot2 = glm_vec3_dot(v, n) * 2.0f;
    out[0] = v[0] - n[0] * dot2;
    out[1] = v[1] - n[1] * dot2;
    out[2] = v[2] - n[2] * dot2;
}

inline void refract(vec3 uv, vec3 n, float etai, vec3 out) {
    float cos_theta = fminf(-glm_vec3_dot(uv, n), 1.0f);
    
    // Perpendicular component
    float scale = etai;
    out[0] = (uv[0] + n[0] * cos_theta) * scale;
    out[1] = (uv[1] + n[1] * cos_theta) * scale;
    out[2] = (uv[2] + n[2] * cos_theta) * scale;
    
    // Parallel component
    float dot = glm_vec3_dot(out, out);
    float parallel = -sqrtf(fabsf(1.0f - dot));
    out[0] += n[0] * parallel;
    out[1] += n[1] * parallel;
    out[2] += n[2] * parallel;
}

inline uint32_t color_to_pixel(vec3 color) {
    uint32_t r = (uint32_t)(fminf(fmaxf(color[0], 0.0f), 0.999f) * 256.0f);
    uint32_t g = (uint32_t)(fminf(fmaxf(color[1], 0.0f), 0.999f) * 256.0f);
    uint32_t b = (uint32_t)(fminf(fmaxf(color[2], 0.0f), 0.999f) * 256.0f);
    
    return 0xFF000000 | (r << 16) | (g << 8) | b;}
