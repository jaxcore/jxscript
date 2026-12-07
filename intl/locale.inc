/* Locale lookup for compact built-in Gregorian and Latin-digit records. */
#include "locale.h"
#ifndef JX_INTL_FR
#define JX_INTL_FR (JX_INTL_LEVEL >= 2)
#endif
#ifndef JX_INTL_FR_CA
#define JX_INTL_FR_CA (JX_INTL_LEVEL >= 2)
#endif
#include "data.inc"
#if JX_INTL_LEVEL && !defined(ESP_PLATFORM) && (defined(__APPLE__) || defined(__linux__))
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

struct JSFormatLocale {
    const char *tag;
    const uint8_t *base;
    const uint8_t *region;
};

#if JX_INTL_LEVEL
typedef struct JSExternalFormatLocale {
    struct JSExternalFormatLocale *next;
    JSFormatLocale locale;
    char tag[18];
    uint8_t bytes[];
} JSExternalFormatLocale;

static void free_external_format_locales(JSContext *ctx)
{
    while (ctx->external_format_locales) {
        JSExternalFormatLocale *entry = ctx->external_format_locales;
        ctx->external_format_locales = entry->next;
        js_free(ctx, entry);
    }
    js_free(ctx, ctx->format_locale_directory);
}

static const JSFormatLocale format_locales[] = {
    {"en", jx_data_en, NULL}, {"en-CA", jx_data_en, jx_data_en_CA},
#if JX_INTL_FR
    {"fr", jx_data_fr, NULL},
#endif
#if JX_INTL_FR_CA
    {"fr-CA", jx_data_fr, jx_data_fr_CA},
#endif
    {"en-IN", jx_data_en, jx_group_en_IN},
    {"hi", jx_data_en, jx_group_hi},
    {"hi-IN", jx_data_en, jx_group_hi},
    {"bn", jx_data_en, jx_group_bn},
    {"bn-BD", jx_data_en, jx_group_bn},
    {"de", jx_data_en, jx_group_de},
    {"de-DE", jx_data_en, jx_group_de},
    {"tr", jx_data_en, jx_group_tr},
    {"tr-TR", jx_data_en, jx_group_tr},
    {"vi", jx_data_en, jx_group_vi},
    {"vi-VN", jx_data_en, jx_group_vi},
    {"es", jx_data_en, jx_group_es},
    {"es-ES", jx_data_en, jx_group_es},
    {"ja", jx_data_en, jx_group_ja}, {"ja-JP", jx_data_en, jx_group_ja},
    {"ko", jx_data_en, jx_group_ko}, {"ko-KR", jx_data_en, jx_group_ko},
    {"zh-Hant", jx_data_en, jx_group_zh_Hant}, {"zh-TW", jx_data_en, jx_group_zh_Hant},
    {"pt-PT", jx_data_en, jx_group_pt_PT},
};

static bool locale_alpha(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

static bool locale_digit(char c) {
    return c >= '0' && c <= '9';
}

static bool locale_equal(const char *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; ++i) {
        if (((unsigned char)a[i] | 32) != ((unsigned char)b[i] | 32))
            return false;
    }
    return true;
}

static FILE *open_format_record(const char *path)
{
    FILE *file;
#if !defined(ESP_PLATFORM) && (defined(__APPLE__) || defined(__linux__))
    int fd = open(path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0)
        return NULL;
    struct stat info;
    file = !fstat(fd, &info) && S_ISREG(info.st_mode) ? fdopen(fd, "rb") : NULL;
    if (!file)
        close(fd);
#else
    file = fopen(path, "rb");
#endif
    return file;
}

static const JSFormatLocale *load_format_locale(JSContext *ctx, const char *tag)
{
    for (JSExternalFormatLocale *entry = ctx->external_format_locales; entry; entry = entry->next)
        if (!strcmp(entry->tag, tag))
            return &entry->locale;
    char path[1024];
    int length = snprintf(path, sizeof(path), "%s/%s.jxl", ctx->format_locale_directory, tag);
    if (length < 0 || (size_t)length >= sizeof(path))
        return NULL;
    FILE *file = open_format_record(path);
    if (!file)
        return NULL;
    const size_t min_header = 1 + JS_LOCALE_EXTERNAL_FIELD_COUNT * 2;
    uint8_t header[8];
    JSExternalFormatLocale *entry = NULL;
    if (fseek(file, 0, SEEK_END) != 0)
        goto done;
    long size = ftell(file);
    if (size <= (long)(sizeof(header) + min_header) ||
        size > (long)(sizeof(header) + min_header + 2 + UINT16_MAX) ||
        fseek(file, 0, SEEK_SET) != 0 ||
        fread(header, 1, sizeof(header), file) != sizeof(header) ||
        memcmp(header, "JXL1", 4))
        goto done;
    size_t bytes = (size_t)size - sizeof(header);
    entry = js_malloc_rt(ctx->rt, sizeof(*entry) + bytes);
    if (!entry)
        goto done;
    if (fread(entry->bytes, 1, bytes, file) != bytes ||
        entry->bytes[bytes - 1])
        goto invalid;
    const unsigned fields = entry->bytes[0];
    const size_t pool_start = 1 + 2 * fields;
    if ((fields != JS_LOCALE_EXTERNAL_FIELD_COUNT && fields != JS_LOCALE_EXTERNAL_FIELD_COUNT + 1) ||
        bytes <= pool_start || bytes - pool_start > UINT16_MAX)
        goto invalid;
    uint32_t checksum = 2166136261u;
    for (size_t i = 0; i < bytes; i++)
        checksum = (checksum ^ entry->bytes[i]) * 16777619u;
    for (size_t i = 0; i < 4; i++)
        if ((uint8_t)(checksum >> (8 * i)) != header[4 + i])
            goto invalid;
    for (size_t i = 1; i < pool_start; i += 2) {
        size_t offset = entry->bytes[i] | (entry->bytes[i + 1] << 8);
        if (offset >= bytes - pool_start || (offset && entry->bytes[pool_start + offset - 1]))
            goto invalid;
    }
    size_t group_offset = 1 + JS_LOCALE_grouping * 2;
    const char *grouping = (const char *)entry->bytes + pool_start +
        (entry->bytes[group_offset] | (entry->bytes[group_offset + 1] << 8));
    if (strlen(grouping) != 3 || strspn(grouping, "123456789") != 3)
        goto invalid;
    strcpy(entry->tag, tag);
    entry->locale = (JSFormatLocale){entry->tag, entry->bytes, NULL};
    entry->next = ctx->external_format_locales;
    ctx->external_format_locales = entry;
    goto done;
invalid:
    js_free(ctx, entry);
    entry = NULL;
done:
    fclose(file);
    return entry ? &entry->locale : NULL;
}

/* The host and formatter bridge pass a Unicode base name (language, optional
   script and region, optional variants). Do not use libc process-global locale. */
static int lookup_locale(JSContext *ctx, const char *tag, const JSFormatLocale **result, bool numbers) {
    if (!tag || !*tag)
        return -1;
    const char *p = tag, *variants = NULL;
    size_t base = 0, scripted = 0, regional = 0;
    bool script = false, region = false;
    for (;;) {
        const char *start = p;
        bool alpha = true, digit = true;
        while (*p && *p != '-') {
            alpha &= locale_alpha(*p);
            digit &= locale_digit(*p);
            if ((!locale_alpha(*p) && !locale_digit(*p)) || p-start == 8)
                return -1;
            ++p;
        }
        size_t len = p - start;
        if (start == tag) {
            if (!alpha || len < 2 || len == 4)
                return -1;
            base = len;
        } else if (!script && !region && !variants && alpha && len == 4) {
            script = true;
            scripted = p - tag;
        } else if (!region && !variants && ((alpha && len == 2) || (digit && len == 3))) {
            region = true;
            regional = p - tag;
        } else if (len >= 5 || (len == 4 && locale_digit(*start))) {
            if (!variants)
                variants = start;
            for (const char *v = variants; v < start;) {
                const char *end = strchr(v, '-');
                if ((size_t)(end-v) == len && locale_equal(v, start, len))
                    return -1;
                v = end + 1;
            }
        } else {
            return -1;
        }
        if (!*p)
            break;
        ++p;
    }
    const size_t builtins = 2 + JX_INTL_FR + JX_INTL_FR_CA;
    if (ctx->format_locale_directory) {
        size_t lengths[] = {regional, scripted, base};
        for (size_t i = 0; i < countof(lengths); i++) {
            size_t n = lengths[i];
            if (!n)
                continue;
            // A matching built-in supplies this locale. An SD region may still
            // override a less specific built-in parent on an earlier iteration.
            bool builtin = false;
            for (size_t j = 0; j < builtins; j++) {
                const char *tag_name = format_locales[j].tag;
                if (strlen(tag_name) == n && locale_equal(tag, tag_name, n)) {
                    builtin = true;
                    break;
                }
            }
            if (builtin)
                break;
            char name[18];
            bool upper = false;
            for (size_t j = 0; j < n; j++) {
                char c = tag[j];
                if (c == '-') {
                    upper = true;
                } else if (locale_alpha(c)) {
                    c = upper ? (c & ~32) : (c | 32);
                    // A script uses title case, a region uses uppercase.
                    if (script && j == base + 1)
                        upper = false;
                }
                name[j] = c;
            }
            name[n] = 0;
            const JSFormatLocale *entry = load_format_locale(ctx, name);
            if (!entry && !script && n == regional) {
                if (!strcmp(name, "zh-TW") || !strcmp(name, "zh-HK") || !strcmp(name, "zh-MO"))
                    entry = load_format_locale(ctx, "zh-Hant");
            }
            if (!entry && !strcmp(name, "zh"))
                entry = load_format_locale(ctx, "zh-Hans");
            if (entry) {
                *result = entry;
                return 1;
            }
        }
    }
    // Complete records precede the number-only grouping overlays.
    size_t count = numbers ? sizeof(format_locales)/sizeof(*format_locales) :
                   builtins;
    size_t longest = 0;
    for (unsigned i = 0; i < count; ++i) {
        const char *name = format_locales[i].tag;
        size_t n = strlen(name);
        if (n > longest && (n == base || n == scripted || n == regional) && locale_equal(tag, name, n)) {
            longest = n;
            *result = &format_locales[i];
            if (n == regional)
                break;
        }
    }
    return longest != 0;
}

static const JSFormatLocale *default_format_locale(JSContext *ctx, bool numbers)
{
    const JSFormatLocale *locale = numbers ? ctx->number_format_locale : ctx->format_locale;
    return locale ? locale : &format_locales[0];
}
#endif

int JS_SetFormatLocaleDirectory(JSContext *ctx, const char *directory)
{
#if JX_INTL_LEVEL
    if (!directory || !*directory || ctx->format_locale_directory)
        return -1;
    ctx->format_locale_directory = js_strdup(ctx, directory);
    if (!ctx->format_locale_directory)
        return -1;
#endif
    return 0;
}

const char *JS_GetFormatLocaleDirectory(JSContext *ctx)
{
#if JX_INTL_LEVEL
    return ctx->format_locale_directory;
#else
    return NULL;
#endif
}

int JS_SetDefaultFormatLocale(JSContext *ctx, const char *tag) {
#if JX_INTL_LEVEL
    const JSFormatLocale *locale = &format_locales[0];
    if (tag && lookup_locale(ctx, tag, &locale, false) < 0)
        return -1;
    ctx->regional_collation = 0;
    if (tag && strlen(tag) >= 2 && (!tag[2] || tag[2] == '-')) {
        if (locale_equal(tag,"de",2)) ctx->regional_collation = 1;
        if (locale_equal(tag,"th",2)) ctx->regional_collation = 2;
    }
    ctx->format_locale = locale;
    if (tag) lookup_locale(ctx, tag, &locale, true);
    ctx->number_format_locale = locale;
#endif
    return 0;
}

const char *JS_GetDefaultFormatLocale(JSContext *ctx) {
#if JX_INTL_LEVEL
    return default_format_locale(ctx, true)->tag;
#else
    return NULL;
#endif
}

int JS_ResolveFormatLocale(JSContext *ctx, const char *const *tags, size_t count,
                           const JSFormatLocale **result) {
    *result = NULL;
#if JX_INTL_LEVEL
    const JSFormatLocale *locale = default_format_locale(ctx, false);
    bool found = false;
    for (size_t i = 0; i < count; ++i) {
        const JSFormatLocale *candidate;
        int match = lookup_locale(ctx, tags[i], &candidate, false);
        if (match < 0)
            return -1;
        if (!found && match) {
            locale = candidate;
            found = true;
        }
    }
    *result = locale;
    return 1;
#else
    return 0;
#endif
}

const char *JS_FormatLocaleTag(const JSFormatLocale *locale) {
    return locale->tag;
}

const char *JS_FormatLocaleField(const JSFormatLocale *locale, JSLocaleField field) {
    if ((unsigned)field >= locale->base[0])
        return NULL;
    const uint8_t *table = locale->base;
    const uint8_t *offset = table + 1 + field*2;
    const uint8_t *pool = table + 1 + table[0]*2;
    if (locale->region) {
        const uint8_t *region = locale->region;
        for (unsigned i = 0; i < region[0]; ++i) {
            const uint8_t *entry = region + 1 + i*3;
            if (entry[0] == field) {
                offset = entry+1;
                pool = region + 1 + region[0]*3;
                break;
            }
        }
    }
    return (const char *)(pool + (offset[0] | (offset[1] << 8)));
}
