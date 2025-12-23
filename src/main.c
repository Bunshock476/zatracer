#include "time.h"

#include <cglm/cglm.h>

#include "camera.h"
#include "objects.h"
#include "utils.h"
#include "window.h"

static void create_world();

int main() {
    init_thread_rng((unsigned int)time(NULL));

    Window window = {0};
    window_init(&window, 1280, 720, "ZATRACER");

    rb_init(&window.rb, 1280, 720);

    Camera camera;
    camera_init(
        &camera,
        1280,
        16.0f / 9.0f,
        500,
        50,
        20.0f,
        (vec3){13.0f, 2.0f, 3.0f},
        (vec3){0.0f, 0.0f, 0.0f},
        (vec3){0.0f, 1.0f, 0.0f},
        0.6f,
        10.0f
    );

    SphereList sphere_list = {0};

    create_world(&sphere_list);

    camera_render(&camera, &sphere_list, &window.rb);

    while (!window.should_quit) {
        window_process_events(&window);
    }

    rb_deinit(&window.rb);
    
    window_deinit(&window);

    return 0;
}

static void create_world(SphereList* sl) {
    // Ground
    sphere_list_add(
        sl,
        (vec3){0, -1000.0f, 0.0f},
         1000.0f,
        (Material){
            .type = MATERIALTYPE_LAMBERTIAN,
            .lambertian = {.albedo = {0.5f, 0.5f, 0.5f}}
        }
    );

    for (int a = -11; a < 11; a++) {
        for (int b = -11; b < 11; b++) {
            float choose_mat = randf(0.0f, 1.0f);
            vec3 center = {a + 0.9f * randf(0.0f, 1.0f), 0.2f, b + 0.9f * randf(0.0f, 1.0f)};

            vec3 cond;
            glm_vec3_sub(center, (vec3){4, 0.2f, 0}, cond);
            if (sqrtf(glm_vec3_dot(cond, cond)) > 0.9f) {
                if (choose_mat < 0.8f) {
                    vec3 color1;
                    vec3_random(0.0f, 1.0f, color1);
                    vec3 color2;
                    vec3_random(0.0f, 1.0f, color2);
                    glm_vec3_mul(color1, color2, color2);
                    Material mat = {0};
                    mat.type = MATERIALTYPE_LAMBERTIAN;
                    glm_vec3_copy(color2, mat.lambertian.albedo);
                    sphere_list_add(
                        sl,
                        center,
                        0.2f,
                        mat
                    );
                } else if (choose_mat < 0.95f) {
                    vec3 color1;
                    vec3_random(0.5f, 1.0f, color1);
                    Material mat = {0};
                    mat.type = MATERIALTYPE_METAL;
                    mat.metal.fuzz = randf(0.0f, 0.5f);
                    glm_vec3_copy(color1, mat.metal.albedo);
                    sphere_list_add(
                        sl,
                        center,
                        0.2f,
                        mat
                    );
                } else {
                    Material mat = {0};
                    mat.type = MATERIALTYPE_DIELECTRIC;
                    mat.dielectric.refraction_index = 1.5f;
                    sphere_list_add(
                        sl,
                        center,
                        0.2f,
                        mat
                    );
                }
            }
        }
    }

    sphere_list_add(
        sl,
        (vec3){0, 1, 0},
        1.0f,
        (Material){
            .type = MATERIALTYPE_DIELECTRIC,
            .dielectric = {.refraction_index = 1.5f}
        }
    );

    sphere_list_add(
        sl,
        (vec3){-4, 1, 0},
        1.0f,
        (Material){
            .type = MATERIALTYPE_LAMBERTIAN,
            .lambertian = {.albedo = {0.4f, 0.2f, 0.1f}}
        }
    );

    sphere_list_add(
        sl,
        (vec3){4, 1, 0},
        1.0f,
        (Material){
            .type = MATERIALTYPE_METAL,
            .metal = {.albedo = {0.7f, 0.6f, 0.5f}, .fuzz = 0.0f}
        }
    );
}
