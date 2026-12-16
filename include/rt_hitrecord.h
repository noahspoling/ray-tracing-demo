#ifndef RT_HITRECORD_H
#define RT_HITRECORD_H

#include <stdbool.h>

#include "vector_math.h"
#include "rt_ray.h"

typedef struct RT_HitRecord {
    Vector3 point;
    Vector3 normal;
    double  t;
    bool    front_face;
} RT_HitRecord;

// Sets front_face and normal so the normal always points against the ray.
// NOTE: outward_normal is assumed to have unit length.
void RT_HitRecord_set_face_normal(RT_HitRecord *hit_record, RT_Ray r, Vector3 outward_normal);

#endif // HITRECORD_H