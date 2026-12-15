#ifndef COLLISION_H
#define COLLISION_H

#include <stdbool.h>

#include "vector_math.h"
#include "ray.h"

typedef struct HitRecord {
    Vector3 point;
    Vector3 normal;
    double  t;
    bool    front_face;
} HitRecord;

// Sets front_face and normal so the normal always points against the ray.
// NOTE: outward_normal is assumed to have unit length.
void HitRecord_set_face_normal(HitRecord *hit_record, Ray r, Vector3 outward_normal);

#endif // COLLISION_H