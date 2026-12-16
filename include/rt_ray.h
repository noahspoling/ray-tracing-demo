#ifndef RT_RAY_H
#define RT_RAY_H

#include "vector_math.h"

typedef struct RT_Ray {
    Vector3 origin;
    Vector3 direction;
} RT_Ray;

Vector3 Ray_at(RT_Ray ray, double t);

#endif // RT_RAY_H