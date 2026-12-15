#ifndef RT_CORE_H
#define RT_CORE_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <math.h>

// Constants

#define RT_INFINITY ((double)INFINITY)
#define RT_PI       3.14159265358979323846

#define RT_DEG2RAD  (RT_PI / 180.0f)
#define RT_RAD2DEG  (180.0f / RT_PI)

static inline double degrees_to_radians(double degrees) {
    return degrees * RT_DEG2RAD;
}

static inline double radians_to_degrees(double radians) {
    return radians * RT_RAD2DEG;
}

#include "vector_math.h"
#include "color.h"
#include "ray.h"
#include "collision.h"
#include "shape.h"
#include "hittable_list.h"

#endif // RT_CORE_H