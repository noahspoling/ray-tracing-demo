// The one translation unit that compiles fenster's implementation.
// Everything else is built with FENSTER_HEADER (set in CMakeLists.txt) and so
// only sees the declarations; without that every file including rt_core.h
// would define fenster_open & co. and the link would fail with duplicates.
#undef FENSTER_HEADER
#include "fenster.h"
