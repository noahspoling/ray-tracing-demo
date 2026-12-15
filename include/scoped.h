#define SCOPED_CAT_(a, b) a##b
#define SCOPED_CAT(a, b)  SCOPED_CAT_(a, b)
#define SCOPED_FLAG       SCOPED_CAT(scoped_once_, __LINE__)

#define scoped(decl, cleanup)                                                                      \
    for (int SCOPED_FLAG = 1; SCOPED_FLAG; SCOPED_FLAG = 0)                                        \
        for (decl; SCOPED_FLAG; SCOPED_FLAG = 0, (cleanup))