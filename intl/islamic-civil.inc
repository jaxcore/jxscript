static int64_t islamic_civil_year_start(int64_t year)
{
    return -492148 + (year - 1) * 354 + floor_div_int64(3 + 11 * year, 30);
}

static int islamic_month_offset(int month)
{
    int preceding = month - 1;
    return preceding * 30 - preceding / 2;
}

#if JX_INTL_LEVEL
/* ICU 78 / CLDR month names, shared with the Temporal arithmetic calendars. */
static const char *const islamic_month_labels[2][3][12] = {
        {
            { "Muharram", "Safar", "Rabiʻ I", "Rabiʻ II", "Jumada I", "Jumada II", "Rajab", "Shaʻban", "Ramadan", "Shawwal", "Dhuʻl-Qiʻdah", "Dhuʻl-Hijjah" },
            { "Muh.", "Saf.", "Rab. I", "Rab. II", "Jum. I", "Jum. II", "Raj.", "Sha.", "Ram.", "Shaw.", "Dhuʻl-Q.", "Dhuʻl-H." },
            { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12" },
        },
        {
            { "mouharram", "safar", "rabia al awal", "rabia ath-thani", "joumada al oula", "joumada ath-thania", "rajab", "chaabane", "ramadan", "chawwal", "dhou al qi`da", "dhou al-hijja" },
            { "mouh.", "saf.", "rab. aw.", "rab. th.", "joum. oul.", "joum. tha.", "raj.", "chaa.", "ram.", "chaw.", "dhou. q.", "dhou. h." },
            { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12" },
        },
    };
#endif
