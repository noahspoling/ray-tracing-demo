#define DEFER_CAT_(a, b) a##b
#define DEFER_CAT(a, b)  DEFER_CAT_(a, b)
#define defer(cleanup)                                                                             \
    for (int DEFER_CAT(defer_once_, __LINE__) = 1; DEFER_CAT(defer_once_, __LINE__);               \
         DEFER_CAT(defer_once_, __LINE__)     = 0, (cleanup))