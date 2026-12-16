#include "rt_hitrecord.h"

void RT_HitRecord_set_face_normal(RT_HitRecord *hit_record, RT_Ray r, Vector3 outward_normal) {
    hit_record->front_face = Vector3DotProduct(r.direction, outward_normal) < 0.0f;
    hit_record->normal = hit_record->front_face ? outward_normal : Vector3Negate(outward_normal);
}
