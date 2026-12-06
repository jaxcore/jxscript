/* Calendar fields are projected from an ISO day. ISO storage remains the
   source of truth for comparing instants and passing dates to time zones. */
enum { CAL_ISO, CAL_GREGORY, CAL_BUDDHIST, CAL_ROC,
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
       CAL_ISLAMIC_CIVIL, CAL_ISLAMIC_TBLA, CAL_COPTIC, CAL_ETHIOPIC, CAL_ETHIOAA,
#endif
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
       CAL_HEBREW,
#endif
       CAL_COUNT };

static const char *const calendar_ids[] = {
    "iso8601", "gregory", "buddhist", "roc",
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    "islamic-civil", "islamic-tbla", "coptic", "ethiopic", "ethioaa",
#endif
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    "hebrew",
#endif
};

typedef struct {
    int year, month, day, era_year;
    const char *era;
} CalendarFields;

#ifdef JAXCORE_JS_TEMPORAL_HEBREW
#include "jaxcore-temporal-hebrew.inc"
#endif

static int calendar_lookup(const char *s, size_t length)
{
    for (int i = 0; i < countof(calendar_ids); i++) {
        const char *id = calendar_ids[i];
        size_t n = strlen(id);
        if (n != length)
            continue;
        size_t j = 0;
        while (j < n && (s[j] == id[j] || (s[j] >= 'A' && s[j] <= 'Z' && (s[j] | 32) == id[j])))
            j++;
        if (j == n)
            return i;
    }
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    if (length == 19 && !memcmp(s, "ethiopic-amete-alem", 19))
        return CAL_ETHIOAA;
    if (length == 8 && !memcmp(s, "islamicc", 8))
        return CAL_ISLAMIC_CIVIL;
#endif
    return -1;
}

static int calendar_month_count(int cal, int year)
{
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    if (cal == CAL_HEBREW)
        return 12 + hebrew_leap(year);
#endif
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    if (cal >= CAL_COPTIC && cal <= CAL_ETHIOAA)
        return 13;
#endif
    return 12;
}

enum { CAL_MONTH_LEAP = 16 };

static int calendar_month_code(int cal, int year, int month)
{
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    if (cal == CAL_HEBREW) {
        int code = hebrew_month_code(year, month);
        return code == HEBREW_ADAR_I ? 5 | CAL_MONTH_LEAP : code;
    }
#endif
    return month;
}

static int calendar_month_from_code(int cal, int year, int code, bool reject)
{
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    if (cal == CAL_HEBREW)
        return hebrew_month_from_code(year, code == (5 | CAL_MONTH_LEAP) ? HEBREW_ADAR_I : code, reject);
#endif
    return code > 0 && code <= calendar_month_count(cal, year) ? code : 0;
}

static int64_t calendar_month_index(int cal, int64_t year, int month)
{
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    if (cal == CAL_HEBREW)
        return hebrew_months_before(year) + month - 1;
#endif
    return year * calendar_month_count(cal, 0) + month - 1;
}

static int64_t calendar_year_at_month(int cal, int64_t index)
{
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    if (cal == CAL_HEBREW) {
        int64_t year = floor_div_int64(19 * index + 234, 235);
        return year + (index >= hebrew_months_before(year + 1));
    }
#endif
    return floor_div_int64(index, calendar_month_count(cal, 0));
}

#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
static bool calendar_islamic(int cal)
{
    return cal == CAL_ISLAMIC_CIVIL || cal == CAL_ISLAMIC_TBLA;
}

/* Fixed epochs are Gregorian epoch-day numbers. Islamic versions differ
   by one day. Coptic and Ethiopic use a four-year leap cycle. */
static int64_t arithmetic_year_start(int cal, int64_t year)
{
    if (calendar_islamic(cal))
        return (cal == CAL_ISLAMIC_CIVIL ? -492148 : -492149) +
               (year - 1) * 354 + floor_div_int64(3 + 11 * year, 30);
    if (cal == CAL_ETHIOAA)
        year -= 5500;
    return (cal == CAL_COPTIC ? -615558 : -716367) +
           (year - 1) * 365 + floor_div_int64(year, 4);
}

static int64_t arithmetic_month_offset(int cal, int month)
{
    return (int64_t)(month - 1) * 30 - (calendar_islamic(cal) ? (month - 1) / 2 : 0);
}
#endif

static int calendar_iso_year(int cal, int year)
{
    return year + (cal == CAL_BUDDHIST ? -543 : cal == CAL_ROC ? 1911 : 0);
}

static int calendar_year_days(int cal, int year)
{
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    if (cal == CAL_HEBREW)
        return hebrew_year_start(year + 1) - hebrew_year_start(year);
#endif
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    if (cal >= CAL_ISLAMIC_CIVIL)
        return arithmetic_year_start(cal, (int64_t)year + 1) - arithmetic_year_start(cal, year);
#endif
    return days_in_year(calendar_iso_year(cal, year));
}

static int calendar_month_days(int cal, int year, int month)
{
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    if (cal == CAL_HEBREW)
        return hebrew_month_days(year, month);
#endif
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    if (calendar_islamic(cal))
        return month == 12 ? 29 + (calendar_year_days(cal, year) == 355) : 29 + (month & 1);
    if (cal >= CAL_COPTIC)
        return month == 13 ? 5 + (calendar_year_days(cal, year) == 366) : 30;
#endif
    return iso_month_days(calendar_iso_year(cal, year), month);
}

static int64_t calendar_day(int cal, int year, int month, int day)
{
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    if (cal == CAL_HEBREW)
        return hebrew_day(year, month, day);
#endif
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    if (cal >= CAL_ISLAMIC_CIVIL)
        return arithmetic_year_start(cal, year) + arithmetic_month_offset(cal, month) + day - 1;
#endif
    ISOPlain date = { .year = calendar_iso_year(cal, year), .month = month, .day = day };
    return iso_day(&date);
}

static CalendarFields calendar_project(ISOPlain p)
{
    CalendarFields out = {p.year, p.month, p.day, 0, NULL};
    switch (p.calendar) {
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    case CAL_HEBREW:
        return hebrew_project(iso_day(&p));
#endif
    case CAL_GREGORY:
        out.era = p.year <= 0 ? "bce" : "ce";
        out.era_year = p.year <= 0 ? 1 - p.year : p.year;
        break;
    case CAL_BUDDHIST:
        out.year += 543;
        break;
    case CAL_ROC:
        out.year -= 1911;
        out.era = out.year <= 0 ? "broc" : "roc";
        out.era_year = out.year <= 0 ? 1 - out.year : out.year;
        break;
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    case CAL_ISLAMIC_CIVIL: case CAL_ISLAMIC_TBLA:
    case CAL_COPTIC: case CAL_ETHIOPIC: case CAL_ETHIOAA: {
        int64_t day = iso_day(&p);
        int64_t guess = floor_div_int64(day - arithmetic_year_start(p.calendar, 1),
                                        calendar_islamic(p.calendar) ? 354 : 365) + 1;
        while (day < arithmetic_year_start(p.calendar, guess))
            guess--;
        while (day >= arithmetic_year_start(p.calendar, guess + 1))
            guess++;
        int64_t ordinal = day - arithmetic_year_start(p.calendar, guess);
        out.year = guess;
        out.month = 1;
        while (ordinal >= calendar_month_days(p.calendar, out.year, out.month))
            ordinal -= calendar_month_days(p.calendar, out.year, out.month++);
        out.day = ordinal + 1;
        if (p.calendar == CAL_COPTIC) {
            out.era = out.year <= 0 ? "am-inverse" : "am";
            out.era_year = out.year <= 0 ? 1 - out.year : out.year;
        } else if (p.calendar == CAL_ETHIOPIC) {
            out.era = out.year <= 0 ? "aa" : "am";
            out.era_year = out.year <= 0 ? out.year + 5500 : out.year;
        }
        break;
    }
#endif
    default:
        break;
    }
    return out;
}

/* Temporal era names are identifiers, separate from localized Intl labels. */
static bool calendar_year_from_era(int cal, const char *era, int era_year, int *year)
{
    if (era_year < -1000000 || era_year > 1000000)
        return false;
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    if (cal == CAL_HEBREW && !strcmp(era, "am")) {
        *year = era_year;
        return true;
    }
#endif
    if (cal == CAL_GREGORY) {
        if (!strcmp(era, "ce") || !strcmp(era, "ad")) {
            *year = era_year;
            return true;
        }
        if (!strcmp(era, "bce") || !strcmp(era, "bc")) {
            *year = 1 - era_year;
            return true;
        }
    }
    if (cal == CAL_ROC) {
        if (!strcmp(era, "roc")) {
            *year = era_year;
            return true;
        }
        if (!strcmp(era, "broc") || !strcmp(era, "before-roc")) {
            *year = 1 - era_year;
            return true;
        }
    }
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    if (cal == CAL_COPTIC && (!strcmp(era, "am") || !strcmp(era, "am-inverse"))) {
        *year = !strcmp(era, "am") ? era_year : 1 - era_year;
        return true;
    }
    if (cal == CAL_ETHIOPIC && (!strcmp(era, "am") || !strcmp(era, "aa"))) {
        *year = !strcmp(era, "am") ? era_year : era_year - 5500;
        return true;
    }
#endif
    return false;
}
