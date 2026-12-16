#ifndef MACRO_H
#define MACRO_H

/* Collection of macros */

// Memory macros

#define KB(n)   ((n) * 1024)
#define MB(n)   ((n) * 1024 * 1024)
#define GB(n)   ((n) * 1024 * 1024 * 1024)

// Defer is a common feature in newer languages that C is still being proposed for newer versions
#define DEFER_CAT_(a, b) a##b
#define DEFER_CAT(a, b)  DEFER_CAT_(a, b)
#define defer(cleanup)                                                                             \
    for (int DEFER_CAT(defer_once_, __LINE__) = 1; DEFER_CAT(defer_once_, __LINE__);               \
         DEFER_CAT(defer_once_, __LINE__)     = 0, (cleanup))

#define SCOPED_CAT_(a, b) a##b
#define SCOPED_CAT(a, b)  SCOPED_CAT_(a, b)
#define SCOPED_FLAG       SCOPED_CAT(scoped_once_, __LINE__)

#define scoped(decl, cleanup)                                                                      \
    for (int SCOPED_FLAG = 1; SCOPED_FLAG; SCOPED_FLAG = 0)                                        \
        for (decl; SCOPED_FLAG; SCOPED_FLAG = 0, (cleanup))

// LOOPS

#define foreach(item, array) \
    for(int keep=1, \
            count=0,\
            size=sizeof (array)/sizeof *(array); \
        keep && count != size; \
        keep = !keep, count++) \
      for(item = (array)+count; keep; keep = !keep)

#define FSM            for(;;)
#define STATE(x)       x##_s 
#define NEXTSTATE(x)   goto x##_s

/* Example use
 FSM {
    STATE(s1):
      ... do stuff ...
      NEXTSTATE(s2);

    STATE(s2):
      ... do stuff ...
      if (k<0) NEXTSTATE(s2); 
      //fallthrough as the switch() cases

    STATE(s3):
      ... final stuff ...
      break;  // Exit from the FSM
 } 
*/

// CLASSES
// List a type's members once in <Name>_FIELDS, then CLASS(Name) generates the struct,
// Name_init() and Name_deinit() from that list.
//   VALUE(type, name, default)            plain data, nothing to free
//   OWNED(Type, name)                     another CLASS: calls Type_init / Type_deinit
//   MANAGED(type, name, cleanup, init)    resource: name = init, later cleanup(&name)

#define CLASS_DECL_VALUE(type, name, ...)            type name;
#define CLASS_DECL_OWNED(type, name)                 type name;
#define CLASS_DECL_MANAGED(type, name, cleanup, ...) type name;

#define CLASS_INIT_VALUE(type, name, ...)            self->name = (__VA_ARGS__);
#define CLASS_INIT_OWNED(type, name)                 type##_init(&self->name);
#define CLASS_INIT_MANAGED(type, name, cleanup, ...) self->name = (__VA_ARGS__);

#define CLASS_DEINIT_VALUE(type, name, ...)
#define CLASS_DEINIT_OWNED(type, name)                 type##_deinit(&self->name);
#define CLASS_DEINIT_MANAGED(type, name, cleanup, ...) cleanup(&self->name);

#define CLASS(name)                                                                                \
    typedef struct name {                                                                          \
        name##_FIELDS(CLASS_DECL_VALUE, CLASS_DECL_OWNED, CLASS_DECL_MANAGED)                      \
    } name;                                                                                        \
    static inline void name##_init(name *self) {                                                   \
        (void)self;                                                                                \
        name##_FIELDS(CLASS_INIT_VALUE, CLASS_INIT_OWNED, CLASS_INIT_MANAGED)                      \
    }                                                                                              \
    static inline void name##_deinit(name *self) {                                                 \
        (void)self;                                                                                \
        name##_FIELDS(CLASS_DEINIT_VALUE, CLASS_DEINIT_OWNED, CLASS_DEINIT_MANAGED)                \
    }

// Portable: init on entry, deinit when the block falls off the end (not on return/break).
#define scoped_class(type, var)                                                                    \
    for (int SCOPED_FLAG = 1; SCOPED_FLAG;)                                                        \
        for (type var; SCOPED_FLAG && (type##_init(&var), 1); SCOPED_FLAG = 0, type##_deinit(&var))

// GCC/Clang: deinit on every exit from the enclosing scope, including return.
#define auto_class(type, var)                                                                      \
    __attribute__((cleanup(type##_deinit))) type var;                                              \
    type##_init(&var)

#endif //MACRO_H