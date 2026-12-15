#ifndef HITTABLE_LIST_H
#define HITTABLE_LIST_H

#include "array.h"
#include "shape.h"

typedef struct HittableList {
    Array_T shapes; // of Shape, by value
    int     count;  // used slots; Array_length() is the capacity
} HittableList;

HittableList HittableList_new (int capacity);
void         HittableList_add (HittableList *list, Shape shape);
bool         HittableList_hit (const HittableList *list, Ray r, double t_min, double t_max, HitRecord *rec);
void         HittableList_free(HittableList *list);

#endif // HITTABLE_LIST_H