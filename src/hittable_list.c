#include "hittable_list.h"

HittableList HittableList_new(int capacity) {
    HittableList list;
    list.shapes = Array_new(capacity, sizeof(Shape));
    list.count  = 0;
    return list;
}

void HittableList_add(HittableList *list, Shape shape) {

    if (list->count == Array_length(list->shapes))
        Array_resize(list->shapes, list->count ? list->count * 2 : 8);

    Array_put(list->shapes, list->count++, &shape);
}

bool HittableList_hit(const HittableList *list, Ray r, double t_min, double t_max, HitRecord *rec) {
    if (list->count == 0)
        return false;
    const Shape *shapes = Array_get(list->shapes, 0);
    HitRecord    temp;
    bool         hit_anything = false;
    double       closest      = t_max;

    for (int i = 0; i < list->count; i++) {

        if (Shape_hit(&shapes[i], r, t_min, closest, &temp)) {
            hit_anything = true;
            closest      = temp.t;
            *rec         = temp;
        }
    }
    return hit_anything;
}

void HittableList_free(HittableList *list) {
    Array_free(&list->shapes);
    list->count = 0;
}
