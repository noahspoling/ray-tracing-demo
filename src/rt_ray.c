#include "rt_ray.h"

Vector3 Ray_at(RT_Ray ray, double t) {
    return Vector3Add(ray.origin, Vector3Scale(ray.direction, t));
}