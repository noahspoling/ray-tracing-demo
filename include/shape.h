#ifndef SHAPE_H
#define SHAPE_H

#include <stdbool.h>

#include "vector_math.h"
#include "ray.h"
#include "collision.h"

typedef enum ShapeType {
    SHAPE_SPHERE,
    SHAPE_OVAL,
    SHAPE_SQUARE,
    SHAPE_RECTANGLE,
    SHAPE_TRIANGLE,
    SHAPE_POLYGON
} ShapeType;

typedef struct Sphere {
    Vector3 center;
    float radius;
} Sphere;

typedef struct Triangle {
    Vector3 points[3];
} Triangle;

typedef struct Shape {
    ShapeType type;
    union {
        Sphere sphere;
    } as;
} Shape;

static inline Shape Shape_sphere(Vector3 center, float radius) {
    return (Shape){ .type = SHAPE_SPHERE, .as.sphere = { center, radius } };
}

// Nearest intersection of r with the sphere in (t_min, t_max); fills rec on a hit.
bool Sphere_hit(const Sphere *sphere, Ray r, double t_min, double t_max, HitRecord *rec);
bool Shape_hit(const Shape *shape, Ray r, double t_min, double t_max, HitRecord *rec);

#endif //SHAPE_H