#include "rt_hittable_list.h"

RT_HittableList RT_HittableList_new(int capacity) {
    RT_HittableList list;
    list.shapes = Array_new(capacity, sizeof(RT_Shape));
    list.count  = 0;
    return list;
}

void RT_HittableList_add(RT_HittableList *list, RT_Shape shape) {

    if (list->count == Array_length(list->shapes))
        Array_resize(list->shapes, list->count ? list->count * 2 : 8);

    Array_put(list->shapes, list->count++, &shape);
}

bool RT_HittableList_hit(const RT_HittableList *list,
                         RT_Ray                 r,
                         double                 t_min,
                         double                 t_max,
                         RT_HitRecord          *rec) {
    if (list->count == 0)
        return false;
    const RT_Shape *shapes = Array_get(list->shapes, 0);
    RT_HitRecord    temp;
    bool            hit_anything = false;
    double          closest      = t_max;

    for (int i = 0; i < list->count; i++) {

        if (RT_Shape_hit(&shapes[i], r, t_min, closest, &temp)) {
            hit_anything = true;
            closest      = temp.t;
            *rec         = temp;
        }
    }
    return hit_anything;
}

void RT_HittableList_free(RT_HittableList *list) {
    Array_free(&list->shapes);
    list->count = 0;
}
