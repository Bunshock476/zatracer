#include "ray.h"

#include <cglm/cglm.h>

void ray_at(Ray* ray, float t, vec3 out) {
    glm_vec3_scale(ray->dir, t, out);
    glm_vec3_add(out, ray->orig, out);
}
