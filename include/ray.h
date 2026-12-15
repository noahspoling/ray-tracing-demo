#ifndef RAY_H
#define RAY_H

#include "vector_math.h"

typedef struct Ray {
    Vector3 origin;
    Vector3 direction;
} Ray;

Vector3 Ray_at(Ray ray, double t);

#endif // RAY_H