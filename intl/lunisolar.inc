#include "../jaxcore-temporal-lunisolar-data.inc"

enum {
    LUNISOLAR_MONTH_BITS = 13,
    LUNISOLAR_START_SHIFT = 17,
    LUNISOLAR_INDEX_SHIFT = 23,
    LUNISOLAR_LUNATION = 295305,      /* 29.5305 days, in units of 1/10000 day */
    LUNISOLAR_SOLAR_YEAR = 3652425,  /* Gregorian mean year in the same units */
};

typedef struct {
    int64_t start, index;
    unsigned long_months;
    int leap_month;
} LunisolarYear;

static int64_t lunisolar_approx_index(int64_t years)
{
    return floor_div_int64(years * LUNISOLAR_SOLAR_YEAR + LUNISOLAR_LUNATION / 2,
                           LUNISOLAR_LUNATION);
}

static int64_t lunisolar_approx_day(int64_t months)
{
    return floor_div_int64(months * LUNISOLAR_LUNATION, 10000);
}

static LunisolarYear lunisolar_year_data(bool dangi, int64_t year)
{
    if (year >= LUNISOLAR_FIRST && year < LUNISOLAR_END) {
        uint32_t data = (dangi ? dangi_years : chinese_years)[year - LUNISOLAR_FIRST];
        int64_t january = days_from_year(year);
        return (LunisolarYear){
            .start = january + ((data >> LUNISOLAR_START_SHIFT) & 63),
            .index = (year - LUNISOLAR_FIRST) * 12 + (data >> LUNISOLAR_INDEX_SHIFT),
            .long_months = data & ((1u << LUNISOLAR_MONTH_BITS) - 1),
            .leap_month = (data >> LUNISOLAR_MONTH_BITS) & 15,
        };
    }

    /* Outside the data range, anchor mean lunations to the nearest table
       boundary. Choose 12 or 13 lunations per year to track the solar year
       and insert the extra month after M06. The approximation stays
       continuous at both boundaries and works in either direction. */
    const int *edges = lunisolar_edges[dangi];
    bool before = year < LUNISOLAR_FIRST;
    int64_t delta = year - (before ? LUNISOLAR_FIRST : LUNISOLAR_END);
    int64_t first = lunisolar_approx_index(delta);
    int64_t count = lunisolar_approx_index(delta + 1) - first;
    int64_t start = lunisolar_approx_day(first);
    unsigned lengths = 0;
    for (int m = 0; m < count; m++) {
        int64_t next = lunisolar_approx_day(first + m + 1);
        lengths |= (unsigned)(next - lunisolar_approx_day(first + m) - 29) << m;
    }
    return (LunisolarYear){
        .start = edges[before ? 0 : 1] + start,
        .index = (before ? 0 : edges[2]) + first,
        .long_months = lengths,
        .leap_month = count == 13 ? 6 : 0,
    };
}

typedef struct {
    int year, month, day, month_code;
} LunisolarDate;

static int lunisolar_month_code(int month, int leap)
{
    return leap && month > leap ? (month - 1) | (month == leap + 1 ? 16 : 0) : month;
}

static LunisolarDate lunisolar_date(bool dangi, int64_t day, int year)
{
    LunisolarYear lunar = lunisolar_year_data(dangi, year);
    if (day < lunar.start)
        lunar = lunisolar_year_data(dangi, --year);
    int ordinal = day - lunar.start;
    int month = 1;
    unsigned lengths = lunar.long_months;
    while (ordinal >= 29 + (int)(lengths & 1)) {
        ordinal -= 29 + (lengths & 1);
        month++;
        lengths >>= 1;
    }
    return (LunisolarDate){year, month, ordinal + 1, lunisolar_month_code(month, lunar.leap_month)};
}
