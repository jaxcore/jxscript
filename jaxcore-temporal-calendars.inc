/* Calendar fields are projected from an ISO day. ISO storage remains the
   source of truth for comparing instants and passing dates to time zones. */
enum { CAL_ISO, CAL_GREGORY, CAL_BUDDHIST, CAL_ROC, CAL_JAPANESE, CAL_INDIAN, CAL_PERSIAN,
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
       CAL_ISLAMIC_CIVIL, CAL_ISLAMIC_TBLA, CAL_ISLAMIC_UMALQURA, CAL_COPTIC, CAL_ETHIOPIC, CAL_ETHIOAA,
       CAL_CHINESE, CAL_DANGI,
#endif
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
       CAL_HEBREW,
#endif
       CAL_COUNT };

static const char *const calendar_ids[] = {
    "iso8601", "gregory", "buddhist", "roc", "japanese", "indian", "persian",
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    "islamic-civil", "islamic-tbla", "islamic-umalqura", "coptic", "ethiopic", "ethioaa",
    "chinese", "dangi",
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

enum { CAL_MONTH_LEAP = 16 };

#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
#include "jaxcore-temporal-lunisolar.inc"
#endif

static bool calendar_lunisolar(int cal)
{
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    return cal == CAL_CHINESE || cal == CAL_DANGI;
#else
    return false;
#endif
}

static bool calendar_variable_months(int cal)
{
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    if (cal == CAL_HEBREW)
        return true;
#endif
    return calendar_lunisolar(cal);
}

static int calendar_month_count(int cal, int year)
{
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    if (cal == CAL_HEBREW)
        return 12 + hebrew_leap(year);
#endif
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    if (calendar_lunisolar(cal))
        return 12 + !!lunisolar_year(cal, year).leap_month;
    if (cal >= CAL_COPTIC && cal <= CAL_ETHIOAA)
        return 13;
#endif
    return 12;
}

static int calendar_month_code(int cal, int year, int month)
{
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    if (cal == CAL_HEBREW) {
        int code = hebrew_month_code(year, month);
        return code == HEBREW_ADAR_I ? 5 | CAL_MONTH_LEAP : code;
    }
#endif
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    if (calendar_lunisolar(cal))
        return lunisolar_month_code(month, lunisolar_year(cal, year).leap_month);
#endif
    return month;
}

static int calendar_month_from_code(int cal, int year, int code, bool reject)
{
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    if (cal == CAL_HEBREW) {
        if (code == (5 | CAL_MONTH_LEAP))
            code = HEBREW_ADAR_I;
        else if (code < 1 || code > 12)
            return 0;
        return hebrew_month_from_code(year, code, reject);
    }
#endif
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    if (calendar_lunisolar(cal))
        return lunisolar_month_from_code(lunisolar_year(cal, year), code, reject);
#endif
    return code > 0 && code <= calendar_month_count(cal, year) ? code : 0;
}

static int64_t calendar_month_index(int cal, int64_t year, int month)
{
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    if (cal == CAL_HEBREW)
        return hebrew_months_before(year) + month - 1;
#endif
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    if (calendar_lunisolar(cal))
        return lunisolar_year(cal, year).index + month - 1;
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
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    if (calendar_lunisolar(cal)) {
        int64_t year = LUNISOLAR_FIRST + floor_div_int64(index * LUNISOLAR_LUNATION,
                                                        LUNISOLAR_SOLAR_YEAR);
        while (index < lunisolar_year(cal, year).index)
            year--;
        while (index >= lunisolar_year(cal, year + 1).index)
            year++;
        return year;
    }
#endif
    return floor_div_int64(index, calendar_month_count(cal, 0));
}

#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
#include "jaxcore-temporal-umalqura.inc"

static bool calendar_islamic(int cal)
{
    return cal >= CAL_ISLAMIC_CIVIL && cal <= CAL_ISLAMIC_UMALQURA;
}

/* Fixed epochs are Gregorian epoch-day numbers. Islamic versions differ
   by one day. Coptic and Ethiopic use a four-year leap cycle. */
static int64_t arithmetic_year_start(int cal, int64_t year)
{
    if (calendar_islamic(cal)) {
        int64_t start = islamic_civil_year_start(year) - (cal == CAL_ISLAMIC_TBLA);
        if (cal == CAL_ISLAMIC_UMALQURA) {
            unsigned pattern = umalqura_year_pattern(year);
            if (pattern)
                start += (int)(pattern >> UMALQURA_CORRECTION_SHIFT) - 1;
        }
        return start;
    }
    if (cal == CAL_ETHIOAA)
        year -= 5500;
    return (cal == CAL_COPTIC ? -615558 : -716367) +
           (year - 1) * 365 + floor_div_int64(year, 4);
}

static int64_t arithmetic_month_offset(int cal, int year, int month)
{
    int preceding = month - 1;
    if (cal == CAL_ISLAMIC_UMALQURA) {
        unsigned pattern = umalqura_year_pattern(year);
        if (pattern) {
            int days = preceding * 29;
            for (unsigned bits = pattern & ((1u << preceding) - 1); bits; bits &= bits - 1)
                days++;
            return days;
        }
    }
    return calendar_islamic(cal) ? islamic_month_offset(month) : preceding * 30;
}
#endif

enum { INDIAN_YEAR_OFFSET = 78 };

static int64_t indian_year_start(int year)
{
    int iso_year = year + INDIAN_YEAR_OFFSET;
    int day = days_in_year(iso_year) == 366 ? 21 : 22;
    return iso_day(&(ISOPlain){.year = iso_year, .month = 3, .day = day});
}

enum { PERSIAN_YEAR_OFFSET = 621 };

static int64_t persian_year_start(int year)
{
    /* 1 Farvardin 1 AP is 622-03-21. Use the 33-year cycle, with the
       leap-day postponements used by ICU 78 for years beyond the cycle
       data in the Iranian calendar authority's 1206–1498 AP table.
       https://github.com/unicode-org/icu/blob/release-78.1/icu4c/source/i18n/persncal.cpp */
    static const uint16_t postponed_leap_years[] = {
        1502, 1601, 1634, 1667, 1700, 1733, 1766, 1799, 1832, 1865, 1898, 1931,
        1964, 1997, 2030, 2059, 2063, 2096, 2129, 2158, 2162, 2191, 2195, 2224,
        2228, 2257, 2261, 2290, 2294, 2323, 2327, 2356, 2360, 2389, 2393, 2422,
        2426, 2455, 2459, 2488, 2492, 2521, 2525, 2554, 2558, 2587, 2591, 2620,
        2624, 2653, 2657, 2686, 2690, 2719, 2723, 2748, 2752, 2756, 2781, 2785,
        2789, 2818, 2822, 2847, 2851, 2855, 2880, 2884, 2888, 2913, 2917, 2921,
        2946, 2950, 2954, 2979, 2983, 2987,
    };
    int64_t start = -492268 + ((int64_t)year - 1) * 365 +
                    floor_div_int64(8LL * year + 21, 33);
    if (year <= postponed_leap_years[0] || year > postponed_leap_years[countof(postponed_leap_years) - 1] + 1)
        return start;
    int low = 0, high = countof(postponed_leap_years);
    while (low < high) {
        int mid = (low + high) / 2;
        if (postponed_leap_years[mid] < year - 1)
            low = mid + 1;
        else
            high = mid;
    }
    return start - (low < countof(postponed_leap_years) && postponed_leap_years[low] == year - 1);
}

static int solar_calendar_month_offset(int month)
{
    int preceding = month - 1;
    return preceding * 30 + min_int(preceding, 6);
}

static int calendar_iso_year(int cal, int year)
{
    return year + (cal == CAL_BUDDHIST ? -543 : cal == CAL_ROC ? 1911 :
                   cal == CAL_INDIAN ? INDIAN_YEAR_OFFSET : 0);
}

static int calendar_year_days(int cal, int year)
{
    if (cal == CAL_PERSIAN)
        return persian_year_start(year + 1) - persian_year_start(year);
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    if (cal == CAL_HEBREW)
        return hebrew_year_start(year + 1) - hebrew_year_start(year);
#endif
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    if (calendar_lunisolar(cal))
        return lunisolar_year(cal, year + 1).start - lunisolar_year(cal, year).start;
    if (cal >= CAL_ISLAMIC_CIVIL)
        return arithmetic_year_start(cal, (int64_t)year + 1) - arithmetic_year_start(cal, year);
#endif
    return days_in_year(calendar_iso_year(cal, year));
}

static int calendar_month_days(int cal, int year, int month)
{
    if (cal == CAL_PERSIAN) {
        if (month == 12)
            return 29 + (calendar_year_days(cal, year) == 366);
        return month <= 6 ? 31 : 30;
    }
    if (cal == CAL_INDIAN) {
        if (month == 1)
            return 30 + (calendar_year_days(cal, year) == 366);
        return month <= 6 ? 31 : 30;
    }
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    if (cal == CAL_HEBREW)
        return hebrew_month_days(year, month);
#endif
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    if (calendar_lunisolar(cal))
        return 29 + ((lunisolar_year(cal, year).long_months >> (month - 1)) & 1);
    if (cal == CAL_ISLAMIC_UMALQURA) {
        unsigned pattern = umalqura_year_pattern(year);
        if (pattern)
            return 29 + ((pattern >> (month - 1)) & 1);
    }
    if (calendar_islamic(cal))
        return month == 12 ? 29 + (calendar_year_days(cal, year) == 355) : 29 + (month & 1);
    if (cal >= CAL_COPTIC)
        return month == 13 ? 5 + (calendar_year_days(cal, year) == 366) : 30;
#endif
    return iso_month_days(calendar_iso_year(cal, year), month);
}

static int64_t calendar_day(int cal, int year, int month, int day)
{
    if (cal == CAL_PERSIAN)
        return persian_year_start(year) + solar_calendar_month_offset(month) + day - 1;
    if (cal == CAL_INDIAN) {
        int days = solar_calendar_month_offset(month);
        if (month > 1 && calendar_year_days(cal, year) == 365)
            days--;
        return indian_year_start(year) + days + day - 1;
    }
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    if (cal == CAL_HEBREW)
        return hebrew_day(year, month, day);
#endif
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    if (calendar_lunisolar(cal)) {
        LunisolarYear lunar = lunisolar_year(cal, year);
        return lunar.start + lunisolar_day_offset(lunar, month) + day - 1;
    }
    if (cal >= CAL_ISLAMIC_CIVIL)
        return arithmetic_year_start(cal, year) + arithmetic_month_offset(cal, year, month) + day - 1;
#endif
    ISOPlain date = { .year = calendar_iso_year(cal, year), .month = month, .day = day };
    return iso_day(&date);
}

typedef struct {
    const char *name;
    int epoch_year, start_year;
    uint8_t start_month, start_day;
} JapaneseEra;

/* Meiji year numbering starts in 1868. Dates before Gregorian adoption in
   1873 use the common era in this calendar. Newest eras come first. */
static const JapaneseEra japanese_eras[] = {
    {"reiwa",  2019, 2019,  5,  1},
    {"heisei", 1989, 1989,  1,  8},
    {"showa",  1926, 1926, 12, 25},
    {"taisho", 1912, 1912,  7, 30},
    {"meiji",  1868, 1873,  1,  1},
};

typedef struct {
    const char *current, *inverse;
    int inverse_offset;
} CalendarEras;

static CalendarEras calendar_eras(int cal)
{
    switch (cal) {
    case CAL_GREGORY: case CAL_JAPANESE: return (CalendarEras){"ce", "bce", 0};
    case CAL_BUDDHIST: return (CalendarEras){"be", NULL, 0};
    case CAL_ROC: return (CalendarEras){"roc", "broc", 0};
    case CAL_INDIAN: return (CalendarEras){"shaka", NULL, 0};
    case CAL_PERSIAN: return (CalendarEras){"ap", NULL, 0};
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    case CAL_ISLAMIC_CIVIL: case CAL_ISLAMIC_TBLA: case CAL_ISLAMIC_UMALQURA:
        return (CalendarEras){"ah", "bh", 0};
    case CAL_COPTIC: return (CalendarEras){"am", NULL, 0};
    case CAL_ETHIOPIC: return (CalendarEras){"am", "aa", 5500};
    case CAL_ETHIOAA: return (CalendarEras){"aa", NULL, 0};
#endif
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    case CAL_HEBREW: return (CalendarEras){"am", NULL, 0};
#endif
    default: return (CalendarEras){0};
    }
}

static CalendarFields calendar_project(ISOPlain p)
{
    CalendarFields out = {p.year, p.month, p.day, 0, NULL};
    switch (p.calendar) {
#ifdef JAXCORE_JS_TEMPORAL_HEBREW
    case CAL_HEBREW:
        return hebrew_project(iso_day(&p));
#endif
    case CAL_JAPANESE:
        for (int i = 0; i < countof(japanese_eras); i++) {
            const JapaneseEra *era = &japanese_eras[i];
            if (p.year > era->start_year ||
                (p.year == era->start_year &&
                 (p.month > era->start_month ||
                  (p.month == era->start_month && p.day >= era->start_day)))) {
                out.era = era->name;
                out.era_year = p.year - era->epoch_year + 1;
                return out;
            }
        }
        break;
    case CAL_INDIAN: case CAL_PERSIAN: {
        int64_t day = iso_day(&p);
        int cal = p.calendar;
        if (cal == CAL_INDIAN) {
            out.year = p.year - INDIAN_YEAR_OFFSET;
            if (day < indian_year_start(out.year))
                out.year--;
        } else {
            out.year = p.year - PERSIAN_YEAR_OFFSET;
            while (day < persian_year_start(out.year))
                out.year--;
            while (day >= persian_year_start(out.year + 1))
                out.year++;
        }
        int ordinal = day - calendar_day(cal, out.year, 1, 1);
        out.month = 1;
        while (ordinal >= calendar_month_days(cal, out.year, out.month))
            ordinal -= calendar_month_days(cal, out.year, out.month++);
        out.day = ordinal + 1;
        break;
    }
    case CAL_BUDDHIST:
        out.year += 543;
        break;
    case CAL_ROC:
        out.year -= 1911;
        break;
#ifdef JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS
    case CAL_CHINESE: case CAL_DANGI:
        return lunisolar_project(p);
    case CAL_ISLAMIC_CIVIL: case CAL_ISLAMIC_TBLA: case CAL_ISLAMIC_UMALQURA:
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
        break;
    }
#endif
    default:
        break;
    }
    CalendarEras eras = calendar_eras(p.calendar);
    if (eras.inverse && out.year <= 0) {
        out.era = eras.inverse;
        out.era_year = eras.inverse_offset ? out.year + eras.inverse_offset : 1 - out.year;
    } else if (eras.current) {
        out.era = eras.current;
        out.era_year = out.year;
    }
    return out;
}

/* Temporal era names are identifiers, separate from localized Intl labels. */
static bool calendar_year_from_era(int cal, const char *era, int era_year, int *year)
{
    if (era_year < -1000000 || era_year > 1000000)
        return false;
    if (cal == CAL_JAPANESE) {
        for (int i = 0; i < countof(japanese_eras); i++) {
            if (!strcmp(era, japanese_eras[i].name)) {
                *year = era_year + japanese_eras[i].epoch_year - 1;
                return true;
            }
        }
    }
    if (cal == CAL_GREGORY || cal == CAL_JAPANESE) {
        if (!strcmp(era, "ad"))
            era = "ce";
        else if (!strcmp(era, "bc"))
            era = "bce";
    } else if (cal == CAL_ROC && !strcmp(era, "before-roc")) {
        era = "broc";
    }
    CalendarEras eras = calendar_eras(cal);
    if (eras.current && !strcmp(era, eras.current)) {
        *year = era_year;
        return true;
    }
    if (eras.inverse && !strcmp(era, eras.inverse)) {
        *year = eras.inverse_offset ? era_year - eras.inverse_offset : 1 - era_year;
        return true;
    }
    return false;
}
