#ifndef SHAPE_H
#define SHAPE_H

#include <stdbool.h>

#include "vector_math.h"
#include "rt_ray.h"
#include "rt_hitrecord.h"

typedef enum RT_ShapeType {
    SHAPE_SPHERE,
    SHAPE_OVAL,
    SHAPE_SQUARE,
    SHAPE_RECTANGLE,
    SHAPE_TRIANGLE,
    SHAPE_POLYGON
} RT_ShapeType;

typedef struct RT_Sphere {
    Vector3 center;
    float   radius;
} RT_Sphere;

typedef struct RT_Triangle {
    Vector3 points[3];
} RT_Triangle;

typedef struct RT_Shape {
    RT_ShapeType type;
    union {
        RT_Sphere sphere;
    } as;
} RT_Shape;

static inline RT_Shape RT_Shape_sphere(Vector3 center, float radius) {
    return (RT_Shape){.type = SHAPE_SPHERE, .as.sphere = {center, radius}};
}

// Nearest intersection of r with the sphere in (t_min, t_max); fills rec on a hit.
bool RT_Sphere_hit(const RT_Sphere *sphere,
                   RT_Ray           r,
                   double           t_min,
                   double           t_max,
                   RT_HitRecord    *rec);
bool RT_Shape_hit (const RT_Shape *shape, RT_Ray r, double t_min, double t_max, RT_HitRecord *rec);

#endif // SHAPE_H