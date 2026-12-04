#pragma once
#include "quickjs.h"

/* Sink stays valid until context teardown. Both console names share one object. */
typedef struct { void (*line)(const char *); } jx_console_sink;
int jx_console_install(JSContext *ctx, jx_console_sink *sink);
