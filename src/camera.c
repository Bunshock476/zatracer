#include "camera.h"

#include <threads.h>

#include "ray.h"
#include "objects.h"
#include "utils.h"

void ray_color(Ray* ray, int depth, SphereList* sl, vec3 out_color);
float linear_to_gamma(float linear);
void sample_square(vec3 out);
void get_ray(Camera* camera, int i, int j, Ray* r_out);
void defocus_disk_sample(Camera* camera, vec3 out);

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
) {
    camera->image_width = image_width;
    camera->aspect_ratio = aspect_ratio;
    camera->image_height = (int)(camera->image_width / camera->aspect_ratio);
    camera->samples_per_pixel = samples_per_pixel;
    camera->pixel_samples_scale = 1.0f / camera->samples_per_pixel;
    camera->max_depth = max_depth;
    camera->vfov = vfov;
    glm_vec3_copy(look_from, camera->look_from);
    glm_vec3_copy(look_from, camera->center);
    glm_vec3_copy(look_at, camera->look_at);
    glm_vec3_copy(vup, camera->vup);
    camera->defocus_angle = defocus_angle;
    camera->focus_dist = focus_dist;

    float theta = glm_rad(camera->vfov);
    float h = tanf(theta / 2.0f);
    float viewport_height = 2 * h * camera->focus_dist;
    float viewport_width = viewport_height * ((float)camera->image_width / camera->image_height);

    vec3 focal;
    glm_vec3_sub(camera->look_from, camera->look_at, focal);
    glm_vec3_normalize_to(focal, camera->w);
    glm_vec3_cross(camera->vup, camera->w, focal);
    glm_vec3_normalize_to(focal, camera->u);
    glm_vec3_cross(camera->w, camera->u, camera->v);

    vec3 viewport_u;
    glm_vec3_scale(camera->u, viewport_width, viewport_u);
    vec3 n_v;
    glm_vec3_negate_to(camera->v, n_v);
    vec3 viewport_v;
    glm_vec3_scale(n_v, viewport_height, viewport_v);

    glm_vec3_divs(viewport_u, (float)camera->image_width, camera->pixel_delta_u);
    glm_vec3_divs(viewport_v, (float)camera->image_height, camera->pixel_delta_v);

    vec3 viewport_u_half;
    glm_vec3_scale(viewport_u, 0.5f, viewport_u_half);
    vec3 viewport_v_half;
    glm_vec3_scale(viewport_v, 0.5f, viewport_v_half);
    glm_vec3_scale(camera->w, camera->focus_dist, focal);
    vec3 viewport_upper_left;
    glm_vec3_sub(camera->center, focal, viewport_upper_left);
    glm_vec3_sub(viewport_upper_left, viewport_u_half, viewport_upper_left);
    glm_vec3_sub(viewport_upper_left, viewport_v_half, viewport_upper_left);

    float defocus_radius = camera->focus_dist * tanf(glm_rad(camera->defocus_angle / 2.0f));
    glm_vec3_scale(camera->u, defocus_radius, camera->defocus_disk_u);
    glm_vec3_scale(camera->v, defocus_radius, camera->defocus_disk_v);

    glm_vec3_add(camera->pixel_delta_u, camera->pixel_delta_v, camera->pixel00_loc);
    glm_vec3_scale(camera->pixel00_loc, 0.5f, camera->pixel00_loc);
    glm_vec3_add(camera->pixel00_loc, viewport_upper_left, camera->pixel00_loc);
}

typedef struct ThreadCtx {
    Camera* camera;
    SphereList* sl;
    int row_begin;
    int row_end;
    uint32_t* pixel_buffer;
} ThreadCtx;

int thread_func(void* arg) {
    ThreadCtx* ctx = (ThreadCtx*) arg;
    Camera* camera = ctx->camera;
    SphereList* sl = ctx->sl;

    unsigned int seed = (unsigned int)(
        (ctx->row_begin * 2654435761u) ^  // Large prime
        (GetCurrentThreadId() * 48271u) ^   // Thread ID
        (unsigned int)time(NULL)
    );
    init_thread_rng(seed);

    for (int j = ctx->row_begin; j < ctx->row_end; j++) {
        for (int i = 0; i < camera->image_width; i++) {
            vec3 color = GLM_VEC3_ZERO_INIT;

            for (int sample = 0; sample < camera->samples_per_pixel; sample++) {
                Ray r;
                get_ray(camera, i, j, &r);
                vec3 c;
                ray_color(&r, camera->max_depth, sl, c);
                glm_vec3_add(color, c, color);
            }

            glm_vec3_scale(color, camera->pixel_samples_scale, color);

            int index = j * camera->image_width + i;
            ctx->pixel_buffer[index] = color_to_pixel(color);
        }
    }

    return 0;
}

void camera_render(Camera* camera, SphereList* sl, RenderBuffer* rb) {
    int num_threads = 12;

    int rows_per_thread = camera->image_height / num_threads;
    int remaining_rows = camera->image_height % num_threads;

    ThreadCtx* ctxs = calloc(num_threads, sizeof(ThreadCtx));
    thrd_t* threads = calloc(num_threads, sizeof(thrd_t));

    int current_row = 0;
    for (int i = 0; i < num_threads; i++) {
        ctxs[i].camera = camera;
        ctxs[i].sl = sl;
        ctxs[i].row_begin = current_row;
        ctxs[i].row_end = current_row + rows_per_thread + (i < remaining_rows ? 1 : 0);
        ctxs[i].pixel_buffer = rb->pixels;
        thrd_create(&threads[i], thread_func, &ctxs[i]);

        current_row = ctxs[i].row_end;
    }

    for (int i = 0; i < num_threads; i++) {
        thrd_detach(threads[i]);
        // thrd_join(threads[i], NULL);
    }
}

void ray_color(Ray* ray, int max_depth, SphereList* sl, vec3 out_color) {
    vec3 accumulated_color = {1.0f, 1.0f, 1.0f};
    Ray current_ray = *ray;
    
    for (int depth = 0; depth < max_depth; depth++) {
        HitRecord rec;
        
        if (sphere_list_hit(sl, &current_ray, INTERVAL_INIT(0.001f, FLT_MAX), &rec)) {
            Ray scattered;
            vec3 attenuation;
            
            if (material_scatter(&rec.mat, &current_ray, &rec, attenuation, &scattered)) {
                // Accumulate attenuation
                glm_vec3_mul(accumulated_color, attenuation, accumulated_color);
                current_ray = scattered;
                continue;
            }
            
            // Absorbed
            glm_vec3_zero(out_color);
            return;
        }
        
        // Hit sky - calculate background color
        vec3 unit_dir;
        glm_vec3_normalize_to(current_ray.dir, unit_dir);
        float t = 0.5f * (unit_dir[1] + 1.0f);
        
        // Background gradient: white to blue
        out_color[0] = accumulated_color[0] * (1.0f - t + 0.5f * t);
        out_color[1] = accumulated_color[1] * (1.0f - t + 0.7f * t);
        out_color[2] = accumulated_color[2] * (1.0f - t + 1.0f * t);
        return;
    }
    
    // Max depth reached - return black
    glm_vec3_zero(out_color);
}

// void ray_color(Ray* ray, int depth, SphereList* sl, vec3 out_color) {
//     if (depth <= 0) {
//         glm_vec3_zero(out_color);
//         return;
//     }
//
//     HitRecord rec;
//     if (sphere_list_hit(sl, ray, INTERVAL_INIT(0.001f, FLT_MAX), &rec)) {
//         Ray scattered;
//         vec3 attenuation;
//         if (material_scatter(&rec.mat, ray, &rec, attenuation, &scattered)) {
//             ray_color(&scattered, depth - 1, sl, out_color);
//             glm_vec3_mul(attenuation, out_color, out_color);
//             return;
//         }
//         glm_vec3_zero(out_color);
//         return;
//     }
//
//     vec3 unit_dir;
//     glm_vec3_normalize_to(ray->dir, unit_dir);
//     float a = 0.5f * (unit_dir[1] + 1.0f);
//     vec3 black;
//     glm_vec3_one(black);
//     glm_vec3_scale(black, 1.0f - a, black);
//     vec3 blue = {0.5f, 0.7f, 1.0f};
//     glm_vec3_scale(blue, a, blue);
//     glm_vec3_add(black, blue, out_color);
// }

float linear_to_gamma(float linear) {
    if (linear > 0.0f) {
        return sqrtf(linear);
    }

    return 0;
}

void sample_square(vec3 out) {
    out[0] = randf(-0.5f, 0.5f);
    out[1] = randf(-0.5f, 0.5f);
    out[2] = 0;
}

void get_ray(Camera* camera, int i, int j, Ray* r_out) {
    vec3 off;
    sample_square(off);

    // Compute pixel sample position
    vec3 pixel_sample;
    pixel_sample[0] = camera->pixel00_loc[0] + ((float)i + off[0]) * camera->pixel_delta_u[0] 
                                               + ((float)j + off[1]) * camera->pixel_delta_v[0];
    pixel_sample[1] = camera->pixel00_loc[1] + ((float)i + off[0]) * camera->pixel_delta_u[1] 
                                               + ((float)j + off[1]) * camera->pixel_delta_v[1];
    pixel_sample[2] = camera->pixel00_loc[2] + ((float)i + off[0]) * camera->pixel_delta_u[2] 
                                               + ((float)j + off[1]) * camera->pixel_delta_v[2];

    if (camera->defocus_angle <= 0) {
        glm_vec3_copy(camera->center, r_out->orig);
    } else {
        defocus_disk_sample(camera, r_out->orig);
    }
    glm_vec3_sub(pixel_sample, r_out->orig, r_out->dir);
}

void defocus_disk_sample(Camera* camera, vec3 out) {
    vec3 p;
    random_in_unit_disk(p);
    
    out[0] = camera->center[0] + p[0] * camera->defocus_disk_u[0] + p[1] * camera->defocus_disk_v[0];
    out[1] = camera->center[1] + p[0] * camera->defocus_disk_u[1] + p[1] * camera->defocus_disk_v[1];
    out[2] = camera->center[2] + p[0] * camera->defocus_disk_u[2] + p[1] * camera->defocus_disk_v[2];
}

static __declspec(thread) unsigned int rng_state = 0;

void init_thread_rng(unsigned int seed) {
    rng_state = seed;
}

float randf(float min, float max) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    float t = (float)(rng_state) * (1.0f / 4294967296.0f);
    return min + t * (max - min);
    // return min + ((float)rand() / (float)RAND_MAX) * (max - min);
}
