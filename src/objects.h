#pragma once

#include <cglm/cglm.h>

#include "interval.h"
#include "ray.h"

typedef enum MaterialType {
    MATERIALTYPE_LAMBERTIAN,
    MATERIALTYPE_METAL,
    MATERIALTYPE_DIELECTRIC,
    MATERIALTYPE_COUNT
} MaterialType;

typedef struct Material {
    MaterialType type;
    union {
        struct {
            vec3 albedo;
        } lambertian;
        struct {
            vec3 albedo;
            float fuzz;
        } metal;
        struct {
            float refraction_index;
        } dielectric;
    };
} Material;

typedef struct HitRecord {
    vec3 p;
    vec3 normal;
    float t;
    bool front_face;
    Material mat;
} HitRecord;

bool material_scatter(Material* mat, Ray* ray_in, HitRecord* rec, vec3 attenuation, Ray* scattered);

void hit_record_set_face_normal(HitRecord* rec, Ray* ray, vec3 outward_normal);

typedef struct Sphere {
    vec3 center;
    float radius;
    Material mat;
} Sphere;

bool sphere_hit(Sphere* sphere, Ray* ray, Interval iv, HitRecord* rec);

typedef struct SphereList {
    Sphere* spheres;
    size_t n;
    size_t max;
} SphereList;

void sphere_list_add(SphereList* sl, vec3 center, float radius, Material mat);
bool sphere_list_hit(SphereList* sl, Ray* r, Interval iv, HitRecord* rec);
