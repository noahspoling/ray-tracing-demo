#ifndef RT_HITTABLE_LIST_H
#define RT_HITTABLE_LIST_H

#include "array.h"
#include "rt_shape.h"

typedef struct RT_HittableList {
    Array_T shapes; // of RT_Shape, by value
    int     count;  // used slots; Array_length() is the capacity
} RT_HittableList;

RT_HittableList RT_HittableList_new (int capacity);
void            RT_HittableList_add (RT_HittableList *list, RT_Shape shape);
bool            RT_HittableList_hit (const RT_HittableList *list,
                                     RT_Ray                 r,
                                     double                 t_min,
                                     double                 t_max,
                                     RT_HitRecord          *rec);
void            RT_HittableList_free(RT_HittableList *list);

#endif // HITTABLE_LIST_H