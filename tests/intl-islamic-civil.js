// Run with standalone Islamic civil formatting or the Temporal arithmetic calendars.
for (const [locale, calendar] of [
    ["en", "islamicc"], ["en-u-ca-islamicc", undefined], ["en", "islamic-civil"]
]) {
    const formatter = new Intl.DateTimeFormat(locale, {
        calendar, timeZone:"UTC", year:"numeric", month:"long", day:"numeric", era:"short"
    });
    const resolved = formatter.resolvedOptions();
    if (resolved.calendar !== "islamic-civil" ||
        (calendar === undefined && resolved.locale !== "en-u-ca-islamic-civil"))
        throw Error(JSON.stringify(resolved));
    for (const [date, expected] of [
        ["0622-07-18", "Dhuʻl-Hijjah 29, 1 BH"],
        ["0622-07-19", "Muharram 1, 1 AH"],
        ["2024-03-11", "Ramadan 1, 1445 AH"]
    ]) {
        const actual = formatter.format(new Date(date + "T00:00:00Z"));
        if (actual !== expected) throw Error(date + ": " + actual);
    }
}
