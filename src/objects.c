#include "objects.h"
#include "utils.h"

static float dielectric_reflectance(float cosine, float refraction_index);

bool material_scatter(Material* mat, Ray* ray_in, HitRecord* rec, vec3 attenuation, Ray* scattered) {
    if (mat->type == MATERIALTYPE_LAMBERTIAN) {
        vec3 scatter_dir;
        random_unit_vector(scatter_dir);
        glm_vec3_add(rec->normal, scatter_dir, scatter_dir);

        if (vec3_near_zero(scatter_dir)) {
            glm_vec3_copy(rec->normal, scatter_dir);
        }

        glm_vec3_copy(rec->p, scattered->orig);
        glm_vec3_copy(scatter_dir, scattered->dir);
        glm_vec3_copy(mat->lambertian.albedo, attenuation);

        return true;
    }

    if (mat->type == MATERIALTYPE_METAL) {
        vec3 reflected;
        reflect(ray_in->dir, rec->normal, reflected);
        glm_vec3_normalize(reflected);

        if (mat->metal.fuzz > 0.0f) {
            vec3 fuzz;
            random_unit_vector(fuzz);
            reflected[0] += fuzz[0] * mat->metal.fuzz;
            reflected[1] += fuzz[1] * mat->metal.fuzz;
            reflected[2] += fuzz[2] * mat->metal.fuzz;
        }

        glm_vec3_copy(rec->p, scattered->orig);
        glm_vec3_copy(reflected, scattered->dir);
        glm_vec3_copy(mat->metal.albedo, attenuation);

        return glm_vec3_dot(scattered->dir, rec->normal) > 0;
    }

    if (mat->type == MATERIALTYPE_DIELECTRIC) {
        glm_vec3_one(attenuation);
        float ri = rec->front_face ? 1.0f / mat->dielectric.refraction_index : mat->dielectric.refraction_index;

        vec3 unit_dir;
        glm_vec3_normalize_to(ray_in->dir, unit_dir);

        float cos_theta = fminf(-glm_vec3_dot(unit_dir, rec->normal), 1.0f);
        float sin_theta = sqrtf(1.0f - cos_theta * cos_theta);

        vec3 dir;
        // Cannot refract
        if (ri * sin_theta > 1.0f || dielectric_reflectance(cos_theta, ri) > randf(0.0f, 1.0f)) {
            reflect(unit_dir, rec->normal, dir); 
        } else {
            refract(unit_dir, rec->normal, ri, dir);
        }

        glm_vec3_copy(rec->p, scattered->orig);
        glm_vec3_copy(dir, scattered->dir);

        return true;
    }

    return false;
}

void hit_record_set_face_normal(HitRecord* rec, Ray* ray, vec3 outward_normal) {
    rec->front_face = glm_vec3_dot(ray->dir, outward_normal) < 0;
    glm_vec3_copy(outward_normal, rec->normal);
    if (!rec->front_face) {
        glm_vec3_negate(rec->normal);
    }
}

bool sphere_hit(Sphere* sphere, Ray* ray, Interval iv, HitRecord* rec) {
    vec3 oc;
    glm_vec3_sub(sphere->center, ray->orig, oc);

    float a = glm_vec3_dot(ray->dir, ray->dir);
    float h = glm_vec3_dot(ray->dir, oc);
    float c = glm_vec3_dot(oc, oc) - sphere->radius * sphere->radius;
    float discriminant = h * h - a * c;

    if (discriminant < 0) {
        return false;
    }

    float sqrtd = sqrtf(discriminant);
    
    float root = (h - sqrtd) / a;
    if (!interval_surrounds(iv, root)) {
        root = (h + sqrtd) / a;
        if (!interval_surrounds(iv, root)) {
            return false;
        }
    }

    rec->t = root;
    ray_at(ray, rec->t, rec->p);

    vec3 outward_normal;
    float inv_radius = 1.0f / sphere->radius;
    outward_normal[0] = (rec->p[0] - sphere->center[0]) * inv_radius;
    outward_normal[1] = (rec->p[1] - sphere->center[1]) * inv_radius;
    outward_normal[2] = (rec->p[2] - sphere->center[2]) * inv_radius;
    hit_record_set_face_normal(rec, ray, outward_normal);
    rec->mat = sphere->mat;

    return true;
}

void sphere_list_add(SphereList* sl, vec3 center, float radius, Material mat) {
    if (sl->n == sl->max) {
        sl->max = sl->max ? 2 * sl->max : 1;
        sl->spheres = realloc(sl->spheres, sl->max * sizeof(*sl->spheres));
    }
    Sphere sp;
    sp.radius = radius;
    glm_vec3_copy(center, sp.center);
    sp.mat = mat;
    sl->spheres[sl->n++] = sp;
}

bool sphere_list_hit(SphereList* sl, Ray* r, Interval iv, HitRecord* rec) {
    bool hit_anything = false;
    float closest = iv.max;

    for (int i = 0; i < sl->n; i++) {
        if (sphere_hit(&sl->spheres[i], r, (Interval){iv.min, closest}, rec)) {
            hit_anything = true;
            closest = rec->t;
        }
    }
    return hit_anything;
}

float dielectric_reflectance(float cosine, float refraction_index) {
    float r0 = (1.0f - refraction_index) / (1 + refraction_index);
    r0 = r0 * r0;
    return r0 + (1.0f - r0) * powf((1.0f - cosine), 5);
}
