#include <math.h>
#include <stdbool.h>
#include "vector_math.h"
#include "rt_shape.h"
#include "rt_ray.h"
#include "rt_hitrecord.h"

bool RT_Sphere_hit(const RT_Sphere *sphere,
                   RT_Ray           r,
                   double           t_min,
                   double           t_max,
                   RT_HitRecord    *rec) {
    Vector3 oc           = Vector3Subtract(sphere->center, r.origin);
    float   a            = Vector3LengthSqr(r.direction);
    float   h            = Vector3DotProduct(r.direction, oc);
    float   c            = Vector3LengthSqr(oc) - sphere->radius * sphere->radius;

    float   discriminant = h * h - a * c;
    if (discriminant < 0.0f)
        return false;

    float  sqrtd = sqrtf(discriminant);

    // Find the nearest root that lies in the acceptable range.
    double root  = (h - sqrtd) / a;
    if (root <= t_min || t_max <= root) {
        root = (h + sqrtd) / a;
        if (root <= t_min || t_max <= root)
            return false;
    }

    rec->t     = root;
    rec->point = Ray_at(r, rec->t);
    Vector3 outward_normal =
        Vector3Scale(Vector3Subtract(rec->point, sphere->center), 1.0f / sphere->radius);
    RT_HitRecord_set_face_normal(rec, r, outward_normal);
    return true;
}

bool RT_Shape_hit(const RT_Shape *shape, RT_Ray r, double t_min, double t_max, RT_HitRecord *rec) {
    switch (shape->type) {
    case SHAPE_SPHERE:
        return RT_Sphere_hit(&shape->as.sphere, r, t_min, t_max, rec);
    default:
        return false; // other shape types not implemented yet
    }
}
