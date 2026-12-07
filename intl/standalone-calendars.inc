// DateTimeFormat-only IDs follow the Temporal calendar IDs, if present.
static JSValue js_standalone_calendar_intl(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv)
{
#ifdef JAXCORE_JS_TEMPORAL
    enum { first = CAL_COUNT };
#else
    enum { first = 2 };
#endif
    enum { preceding = first - 1,
#ifdef JAXCORE_JS_INTL_LUNISOLAR
           chinese, dangi,
#endif
#ifdef JAXCORE_JS_INTL_ISLAMIC_CIVIL
           civil,
#endif
           calendar_count };
    if (!argc) {
#ifdef JAXCORE_JS_TEMPORAL
        JSValue ids = js_temporal_calendar_ids(ctx);
#else
        JSValue ids = JS_NewArray(ctx);
#endif
        if (JS_IsException(ids))
            return ids;
        static const char *const names[] = {
#ifndef JAXCORE_JS_TEMPORAL
            "gregory", "iso8601",
#endif
#ifdef JAXCORE_JS_INTL_LUNISOLAR
            "chinese", "dangi",
#endif
#ifdef JAXCORE_JS_INTL_ISLAMIC_CIVIL
            "islamic-civil",
#endif
        };
        for (unsigned i = 0; i < countof(names); i++) {
            JSValue id = JS_NewString(ctx, names[i]);
            if (JS_IsException(id) || JS_DefinePropertyValueUint32(ctx, ids,
                    calendar_count - countof(names) + i, id, JS_PROP_C_W_E) < 0) {
                JS_FreeValue(ctx, ids);
                return JS_EXCEPTION;
            }
        }
        return ids;
    }
#ifdef JAXCORE_JS_INTL_ISLAMIC_CIVIL
    if (argc == 4) {
        const char *id = JS_ToCString(ctx, argv[0]);
        if (!id) return JS_EXCEPTION;
        bool match = !strcmp(id, "islamic-civil");
        JS_FreeCString(ctx, id);
        if (match) {
            int32_t month, width;
            if (JS_ToInt32(ctx, &month, argv[1]) || JS_ToInt32(ctx, &width, argv[3]))
                return JS_EXCEPTION;
            if ((unsigned)month >= 12) return JS_ThrowRangeError(ctx, "invalid Islamic month");
            return JS_NewString(ctx, islamic_month_labels[JS_ToBool(ctx, argv[2])]
                                [width == 3 ? 1 : width == 5 ? 2 : 0][month]);
        }
    }
#endif
    if (argc == 2) {
        int32_t cal;
        if (JS_ToInt32(ctx, &cal, argv[1]))
            return JS_EXCEPTION;
        if ((unsigned)cal >= first && (unsigned)cal < calendar_count) {
            int64_t day;
            if (JS_ToInt64(ctx, &day, argv[0]))
                return JS_EXCEPTION;
            if (day < -100001000 || day > 100001000)
                return JS_ThrowRangeError(ctx, "invalid calendar formatting date");
#ifdef JAXCORE_JS_INTL_ISLAMIC_CIVIL
            if (cal == civil) {
                // The 30-year civil cycle contains 10,631 days.
                int year = floor_div_int64(30 * (day - islamic_civil_year_start(1)) + 10646, 10631);
                int ordinal = day - islamic_civil_year_start(year);
                int month = 1 + (ordinal / 59) * 2;
                if (month > 12) month = 12;
                if (month < 12 && ordinal - islamic_month_offset(month) >= 30) month++;
                JSValue era = JS_NewString(ctx, year > 0 ? "ah" : "bh");
                if (JS_IsException(era)) return JS_EXCEPTION;
                JSValue fields[] = {js_int32(year), js_int32(month), js_int32(ordinal - islamic_month_offset(month) + 1),
                                    js_int32(year > 0 ? year : 1 - year), era};
                return JS_NewArrayFrom(ctx, countof(fields), fields);
            }
#endif
#ifdef JAXCORE_JS_INTL_LUNISOLAR
            int64_t ordinal = day;
            int year = year_from_days(&ordinal);
            LunisolarDate d = lunisolar_date(cal == dangi, day, year);
            JSValue fields[] = {js_int32(d.year), js_int32(d.month), js_int32(d.day),
                                JS_UNDEFINED, JS_UNDEFINED, js_int32(d.month_code)};
            return JS_NewArrayFrom(ctx, countof(fields), fields);
#endif
        }
    }
#ifdef JAXCORE_JS_TEMPORAL
    return js_temporal_intl(ctx, self, argc, argv);
#else
    return JS_ThrowRangeError(ctx, "invalid formatting calendar");
#endif
}
