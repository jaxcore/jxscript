static LunisolarYear lunisolar_year(int cal, int64_t year)
{
    return lunisolar_year_data(cal == CAL_DANGI, year);
}

static int lunisolar_month_from_code(LunisolarYear year, int code, bool reject)
{
    int month = code & ~CAL_MONTH_LEAP;
    if (month < 1 || month > 12)
        return 0;
    if (code & CAL_MONTH_LEAP) {
        if (month == year.leap_month)
            return month + 1;
        if (reject)
            return 0;
    }
    return month + (year.leap_month && month > year.leap_month);
}

static int lunisolar_day_offset(LunisolarYear year, int month)
{
    int preceding = month - 1;
    int days = preceding * 29;
    for (unsigned bits = year.long_months & ((1u << preceding) - 1); bits; bits &= bits - 1)
        days++;
    return days;
}

static CalendarFields lunisolar_project(ISOPlain iso)
{
    LunisolarDate date = lunisolar_date(iso.calendar == CAL_DANGI, iso_day(&iso), iso.year);
    return (CalendarFields){.year = date.year, .month = date.month, .day = date.day};
}

static bool lunisolar_monthday_reference(int cal, int code, int day, bool reject, ISOPlain *reference)
{
    /* ISO reference years from the Intl era and monthCode proposal, Table 6.
       Dates in lunar months late in the year can fall in the next ISO year. */
    static const uint16_t common_30[] = {
        1970, 1972, 1966, 1970, 1972, 1971, 1972, 1971, 1972, 1972, 1970, 1972,
    };
    static const uint16_t leap_29[] = {0, 1947, 1966, 1963, 1971, 1960, 1968, 1957, 2014, 1984, 2033, 0};
    static const uint16_t leap_30[] = {0, 0, 1955, 1944, 1952, 1941, 1938, 0, 0, 0, 0, 0};

    int number = (code & ~CAL_MONTH_LEAP) - 1;
    if (number < 0 || number >= 12 || day < 1 || (day > 30 && reject))
        return false;
    day = min_int(day, 30);
    int year = 1972;
    if (code & CAL_MONTH_LEAP) {
        year = day == 30 ? leap_30[number] : leap_29[number];
        if (year == 2033 && day > 10)
            year++;
        if (!year) {
            if (reject)
                return false;
            code &= ~CAL_MONTH_LEAP;
        }
    }
    if (!(code & CAL_MONTH_LEAP))
        year = day < 30 ? 1972 : cal == CAL_DANGI && number == 2 ? 1968 : common_30[number];

    for (int lunar_year = year; lunar_year >= year - 1; lunar_year--) {
        LunisolarYear lunar = lunisolar_year(cal, lunar_year);
        int month = lunisolar_month_from_code(lunar, code, true);
        if (month && day <= 29 + (int)((lunar.long_months >> (month - 1)) & 1)) {
            ISOPlain p = iso_from_day(lunar.start + lunisolar_day_offset(lunar, month) + day - 1, 0);
            if (p.year == year) {
                p.calendar = cal;
                *reference = p;
                return true;
            }
        }
    }
    return false;
}
