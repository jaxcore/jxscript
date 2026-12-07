/* Hebrew calendar arithmetic in civil month order from Tishri. A Metonic
   cycle has 19 years and 235 months. The epoch is expressed in ISO days. */
enum { HEBREW_EPOCH = -2092590, HEBREW_ADAR_I = 14 };

static int64_t hebrew_months_before(int64_t year)
{
    return floor_div_int64(235 * year - 234, 19);
}

static bool hebrew_leap(int64_t year)
{
    return hebrew_months_before(year + 1) - hebrew_months_before(year) == 13;
}

/* Mean conjunction of Tishri with the forbidden weekdays folded into
   the weekday test. Neighboring conjunctions determine the other delays. */
static int64_t hebrew_elapsed_days(int64_t year)
{
    int64_t months = hebrew_months_before(year);
    int64_t day = 29 * months + floor_div_int64(12084 + 13753 * months, 25920);
    int weekday = (3 * (day + 1)) % 7;
    return day + ((weekday + 7) % 7 < 3);
}

static int64_t hebrew_year_start(int64_t year)
{
    int64_t day = hebrew_elapsed_days(year);
    int delay = hebrew_elapsed_days(year + 1) - day == 356 ? 2 :
                day - hebrew_elapsed_days(year - 1) == 382 ? 1 : 0;
    return HEBREW_EPOCH + day + delay;
}

static int hebrew_month_code(int year, int month)
{
    if (month < 6 || !hebrew_leap(year))
        return month;
    return month == 6 ? HEBREW_ADAR_I : month - 1;
}

static int hebrew_month_from_code(int year, int code, bool reject)
{
    bool leap = hebrew_leap(year);
    if (code == HEBREW_ADAR_I)
        return leap || !reject ? 6 : 0;
    if (code < 1 || code > 12)
        return 0;
    return code + (leap && code >= 6);
}

static int hebrew_month_days(int year, int month)
{
    int code = hebrew_month_code(year, month);
    if (code == HEBREW_ADAR_I)
        return 30;
    if (code == 2 || code == 3) {
        int days = hebrew_year_start(year + 1) - hebrew_year_start(year);
        return 29 + (code == 2 ? days % 10 == 5 : days % 10 != 3);
    }
    return 29 + (code & 1);
}

static int64_t hebrew_day(int year, int month, int day)
{
    int64_t result = hebrew_year_start(year) + day - 1;
    for (int i = 1; i < month; i++)
        result += hebrew_month_days(year, i);
    return result;
}

static CalendarFields hebrew_project(int64_t day)
{
    int year = floor_div_int64((day - HEBREW_EPOCH) * 19, 6940) + 1;
    while (day < hebrew_year_start(year))
        year--;
    while (day >= hebrew_year_start(year + 1))
        year++;
    int ordinal = day - hebrew_year_start(year);
    int month = 1;
    for (;;) {
        int days = hebrew_month_days(year, month);
        if (ordinal < days)
            break;
        ordinal -= days;
        month++;
    }
    return (CalendarFields){year, month, ordinal + 1, year, "am"};
}
