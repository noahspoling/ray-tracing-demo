#include "ray.h"
#include "vector_math.h"

Vector3 Ray_at(Ray ray, double t) {
    return Vector3Add(ray.origin, Vector3Scale(ray.direction, t));
}