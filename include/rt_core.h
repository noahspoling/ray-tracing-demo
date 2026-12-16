#ifndef RT_CORE_H
#define RT_CORE_H

/*
    Header library to include when working with the ray tracing library
*/

// Standard Lib (to remove at some point)
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <math.h>

// Vendorized Code
#include "fenster.h"
#include "vector_math.h"

// Constants
#define RT_INFINITY ((double)INFINITY)

// Library Code
#include "rt_color.h"
#include "rt_ray.h"
#include "rt_hitrecord.h"
#include "rt_shape.h"
#include "rt_hittable_list.h"
#include "rt_camera.h"
#include "rt_render.h"
#include "rt_window.h"

#endif // RT_CORE_H