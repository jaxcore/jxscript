/* Run against each profile: format-locale-test off|en|en-fr|fr|fr-CA [locale-directory]. */
#include "../intl/locale.h"
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "%d: %s\n", __LINE__, #expr); return 1; } } while (0)

static int js_equals(JSContext *ctx, const char *source, const char *expected) {
    JSValue value = JS_Eval(ctx, source, strlen(source), "<locale-test>", JS_EVAL_TYPE_GLOBAL);
    const char *result = JS_IsException(value) ? NULL : JS_ToCString(ctx, value);
    int ok = result && !strcmp(result, expected);
    if (!ok) {
        JSValue error = JS_IsException(value) ? JS_GetException(ctx) : JS_UNDEFINED;
        const char *message = JS_IsUndefined(error) ? NULL : JS_ToCString(ctx, error);
        JSValue stack = JS_IsUndefined(error) ? JS_UNDEFINED : JS_GetPropertyStr(ctx, error, "stack");
        const char *trace = JS_IsUndefined(stack) || JS_IsException(stack) ? NULL : JS_ToCString(ctx, stack);
        fprintf(stderr, "%s\nexpected: %s\nreceived: %s\n", source, expected,
                result ? result : message ? message : "(no result)");
        if (trace)
            fputs(trace, stderr);
        JS_FreeCString(ctx, message);
        JS_FreeCString(ctx, trace);
        JS_FreeValue(ctx, stack);
        JS_FreeValue(ctx, error);
    }
    JS_FreeCString(ctx, result);
    JS_FreeValue(ctx, value);
    return ok;
}

int main(int argc, char **argv) {
    CHECK(argc == 2 || argc == 3);
    JSRuntime *rt = JS_NewRuntime();
    CHECK(rt);
    JSContext *first = JS_NewContext(rt), *second = JS_NewContext(rt);
    CHECK(first && second);
    const JSFormatLocale *locale = NULL;
    const char *requested[] = {"de-DE", "FR-ca", "en-CA"};
    const char *invalid[] = {"en", "fr--CA"};
    if (!strcmp(argv[1], "off")) {
        CHECK(js_equals(first, "typeof Intl", "undefined"));
        CHECK(js_equals(first, "(1234).toLocaleString()", "1234"));
        CHECK(js_equals(first, "(1234n).toLocaleString()", "1234"));
        CHECK(!JS_GetDefaultFormatLocale(first));
        CHECK(JS_ResolveFormatLocale(first, requested, 3, &locale) == 0 && !locale);
    } else {
        int french = !strcmp(argv[1], "en-fr") || !strcmp(argv[1], "fr");
        int canadian = !strcmp(argv[1], "en-fr") || !strcmp(argv[1], "fr-CA");
        CHECK(french || canadian || !strcmp(argv[1], "en"));
        CHECK(JS_SetDefaultFormatLocale(first, "en-CA") == 0);
        CHECK(!strcmp(JS_GetDefaultFormatLocale(second), "en"));
        CHECK(JS_SetDefaultFormatLocale(first, "abcde-variant-VARIANT") == -1);
        CHECK(!strcmp(JS_GetDefaultFormatLocale(first), "en-CA"));
        CHECK(JS_ResolveFormatLocale(first, invalid, 2, &locale) == -1 && !locale);
        CHECK(JS_ResolveFormatLocale(first, requested, 1, &locale) == 1);
        CHECK(!strcmp(JS_FormatLocaleTag(locale), "en-CA"));
        CHECK(!strcmp(JS_FormatLocaleField(locale, JS_LOCALE_dateShort), "y-MM-dd"));
        CHECK(JS_ResolveFormatLocale(second, requested, 3, &locale) == 1);
        CHECK(!strcmp(JS_FormatLocaleTag(locale), canadian ? "fr-CA" : french ? "fr" : "en-CA"));
        CHECK(!strcmp(JS_FormatLocaleField(locale, JS_LOCALE_monthsWide0), french || canadian ? "janvier" : "January"));
        CHECK(!strcmp(JS_FormatLocaleField(locale, JS_LOCALE_group), canadian ? "\xc2\xa0" : french ? "\xe2\x80\xaf" : ","));
        CHECK(js_equals(first, "new Intl.DisplayNames('fr-CA',{type:'region'}).of('US')",
                        french || canadian ? "États-Unis" : "United States"));
        CHECK(js_equals(first, "Intl.DisplayNames.supportedLocalesOf(['fr','fr-CA']).join(',')",
                        french ? "fr,fr-CA" : canadian ? "fr-CA" : ""));
        CHECK(js_equals(first, "new Intl.DisplayNames('fr-CA',{type:'region'}).resolvedOptions().locale",
                        french ? "fr" : canadian ? "fr-CA" : "en"));
        CHECK(js_equals(first, "Intl.supportedValuesOf('currency').includes('CAD')", "true"));
        CHECK(JS_SetDefaultFormatLocale(second, "fr-FR") == 0);
        CHECK(JS_ResolveFormatLocale(second, NULL, 0, &locale) == 1);
        CHECK(!strcmp(JS_FormatLocaleTag(locale), french ? "fr" : "en"));
        CHECK(js_equals(first, "new Date(0).toLocaleDateString(undefined,{timeZone:'UTC'})", "1970-01-01"));
        CHECK(js_equals(second, "new Intl.DateTimeFormat(undefined,{month:'long',timeZone:'UTC'}).format(0)", french ? "janvier" : "January"));
        CHECK(js_equals(first, "Intl.NumberFormat.supportedLocalesOf(['zxx','fr-FR','en-GB']).join(',')", french ? "fr-FR,en-GB" : "en-GB"));
        CHECK(js_equals(first, "(1234n).toLocaleString()", "1,234"));
        CHECK(js_equals(second, "(1.5).toLocaleString()", french ? "1,5" : "1.5"));
        CHECK(JS_SetDefaultFormatLocale(second, "en") == 0);
        CHECK(js_equals(second, "(1.5).toLocaleString()", "1.5"));
        CHECK(JS_SetDefaultFormatLocale(second, "fr-FR") == 0);
        CHECK(js_equals(first, "new Intl.NumberFormat().resolvedOptions().locale", "en-CA"));
        CHECK(js_equals(second, "new Intl.NumberFormat().resolvedOptions().locale", french ? "fr" : "en"));
        CHECK(!strcmp(JS_FormatLocaleField(locale, JS_LOCALE_group), french ? "\xe2\x80\xaf" : ","));
        CHECK(JS_SetDefaultFormatLocale(first, "th-TH") == 0);
        CHECK(js_equals(first, "Intl.Collator().resolvedOptions().locale", "th"));
        CHECK(js_equals(first, "'a-b'.localeCompare('ab')", "0"));
        CHECK(JS_SetDefaultFormatLocale(first, "de-DE") == 0);
        CHECK(js_equals(first, "Intl.Collator().resolvedOptions().locale", "de"));
        if (argc == 3) {
            CHECK(JS_SetFormatLocaleDirectory(first, argv[2]) == 0);
            CHECK(js_equals(first, "Intl.DisplayNames.supportedLocalesOf(['fr','fr-CA']).join(',')", "fr,fr-CA"));
            CHECK(js_equals(first, "new Intl.DisplayNames('fr-CA',{type:'region'}).of('US')", "États-Unis"));
            CHECK(js_equals(first, "new Intl.DisplayNames('fr',{type:'language'}).of('en')", "anglais"));
            CHECK(js_equals(first, "new Intl.NumberFormat('fr-CA').resolvedOptions().locale", "fr-CA"));
            CHECK(js_equals(first, "new Intl.NumberFormat('fr').format(1234.5)", "1 234,5"));
            CHECK(js_equals(first, "new Intl.NumberFormat('fr-CA').format(1234.5)", "1 234,5"));
            CHECK(js_equals(first, "new Intl.DateTimeFormat('fr-CA',{month:'long',timeZone:'UTC'}).format(0)", "janvier"));
            CHECK(JS_SetDefaultFormatLocale(first, "fr-CA") == 0);
            CHECK(js_equals(first, "new Intl.Collator().resolvedOptions().locale", "fr-CA"));
            CHECK(JS_SetDefaultFormatLocale(first, "de-DE") == 0);
            CHECK(js_equals(first, "new Intl.DateTimeFormat().resolvedOptions().locale", "de"));
            CHECK(js_equals(first, "new Date(0).toLocaleDateString(undefined,{timeZone:'UTC'})", "1.1.1970"));
            CHECK(js_equals(first, "new Intl.NumberFormat('de',{style:'currency',currency:'EUR'}).format(1234.5)", "1.234,50 €"));
            CHECK(js_equals(first, "new Intl.NumberFormat('bn').format(1234567.89)", "১২,৩৪,৫৬৭.৮৯"));
            CHECK(js_equals(first, "new Intl.NumberFormat('bn',{style:'currency',currency:'USD'}).format(-1234.5)", "-১,২৩৪.৫০ US$"));
            CHECK(js_equals(first, "new Intl.DateTimeFormat('ja',{dateStyle:'full',timeZone:'UTC'}).format(0)", "1970年1月1日木曜日"));
            CHECK(js_equals(first, "new Intl.DateTimeFormat('ja',{month:'long',weekday:'long',timeZone:'UTC'}).format(0)", "1月 木曜日"));
            CHECK(js_equals(first, "new Intl.DateTimeFormat('zh-TW',{timeStyle:'short',timeZone:'UTC'}).format(0)", "凌晨12:00"));
            CHECK(js_equals(first, "new Intl.DateTimeFormat('ja',{timeStyle:'short',timeZone:'UTC'}).format(0)", "0:00"));
            CHECK(js_equals(second, "Intl.DateTimeFormat.supportedLocalesOf(['ja','de','en']).join(',')", "en"));
            CHECK(js_equals(first, "Intl.DateTimeFormat.supportedLocalesOf(['ja','de','en','zxx']).join(',')", "ja,de,en"));
            CHECK(js_equals(first, "Intl.Collator.supportedLocalesOf(['ja','de','en','zxx']).join(',')", "de,en"));
            CHECK(js_equals(first, "(() => {"
                "if (typeof Intl.DurationFormat !== 'function' || "
                    "!Intl.NumberFormat.supportedLocalesOf('sr').length) return true;"
                "const long = new Intl.DurationFormat('sr',{style:'long'});"
                "const digital = new Intl.DurationFormat('sr',{style:'digital'});"
                "return Intl.DurationFormat.supportedLocalesOf('sr').join(',') === 'sr' && "
                    "[1,2,5,11,12,21,22].map(hours=>long.format({hours})).join(', ') === "
                    "'1 сат, 2 сата, 5 сати, 11 сати, 12 сати, 21 сат, 22 сата' && "
                    "digital.format({hours:1,minutes:2,seconds:3}) === '1.02.03' && "
                    "new Intl.ListFormat('sr').format(['А','Б','В']) === 'А, Б и В';"
                "})()", "true"));
            CHECK(js_equals(first,
                "['ar','bn','de','es','hi','id','it','ja','ko','pt','pt-PT','th','ur','zh-Hans','zh-Hant'].every(tag=>{"
                "const d=new Intl.DateTimeFormat(tag,{dateStyle:'full',timeZone:'UTC'});"
                "const t=new Intl.DateTimeFormat(tag,{timeStyle:'short',timeZone:'UTC'});"
                "const n=new Intl.NumberFormat(tag,{style:'unit',unit:'kilometer',unitDisplay:'long'});"
                "return d.resolvedOptions().locale===tag && n.resolvedOptions().locale===tag &&"
                "d.format(0)===d.formatToParts(0).map(p=>p.value).join('') &&"
                "d.formatRange(0,86400000)===d.formatRangeToParts(0,86400000).map(p=>p.value).join('') &&"
                "t.format(0) && n.format(1234);})", "true"));
        }
    }
    JS_FreeContext(second);
    JS_FreeContext(first);
    JS_FreeRuntime(rt);
    return 0;
}
