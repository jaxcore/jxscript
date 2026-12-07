/* Internal formatter interface; records and strings live at least as long as their context. */
#pragma once
#include "../quickjs.h"
#include "fields.h"

#ifdef __cplusplus
extern "C" {
#endif
typedef struct JSFormatLocale JSFormatLocale;
/* Returns 1 on success, 0 when Intl is disabled, -1 for malformed input.
   Takes base locale identifiers; JS API coercion/extensions belong to the caller. */
int JS_ResolveFormatLocale(JSContext *ctx, const char *const *tags, size_t count,
                           const JSFormatLocale **result);
const char *JS_FormatLocaleTag(const JSFormatLocale *locale);
const char *JS_FormatLocaleField(const JSFormatLocale *locale, JSLocaleField field);
#ifdef __cplusplus
}
#endif
