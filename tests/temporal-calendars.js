import { assert, assertThrows } from "./assert.js";

const { Instant, PlainDate, PlainTime } = Temporal;
const calendars = Intl.supportedValuesOf("calendar");
const arithmetic = calendars.includes("coptic");
const fixtures = [
    ["gregory", 2024, 3, 1],
    ["buddhist", 2567, 3, 1],
    ["roc", 113, 3, 1],
];
const arithmeticFixtures = [
    ["islamic-civil", 1445, 8, 20],
    ["islamic-tbla", 1445, 8, 21],
    ["islamic-umalqura", 1445, 8, 20],
    ["coptic", 1740, 6, 22],
    ["ethiopic", 2016, 6, 22],
    ["ethioaa", 7516, 6, 22],
];
if (arithmetic)
    fixtures.push(...arithmeticFixtures);
else
    for (const [calendar] of arithmeticFixtures) {
        assert(!calendars.includes(calendar));
        assertThrows(RangeError, () => PlainDate.from(`2024-03-01[u-ca=${calendar}]`));
    }

for (const [calendar, year, month, day] of fixtures) {
    assert(calendars.includes(calendar));
    const date = PlainDate.from({ calendar, year, month, day });
    assert(date.withCalendar("iso8601").toString(), "2024-03-01");
    assert([date.year, date.month, date.day], [year, month, day]);
    assert(date.add({ months: 1 }).subtract({ months: 1 }).equals(date));
    assert(date.toZonedDateTime("UTC").calendarId, calendar);
    const formatter = new Intl.DateTimeFormat("en-US", { calendar, year: "numeric", timeZone: "UTC" });
    assert(formatter.formatToParts(date).find(part => part.type === "year").value, `${year}`);
}

const bce = PlainDate.from({ calendar: "gregory", era: "bce", eraYear: 1, month: 3, day: 1 });
assert(bce.year, 0);
assert(bce.era, "bce");
assert(bce.add({ years: 1 }).era, "ce");

assert(calendars.includes("japanese"));
const japaneseEraBoundaries = [
    ["1872-12-31", "ce", 1872, "meiji", 6],
    ["1912-07-29", "meiji", 45, "taisho", 1],
    ["1926-12-24", "taisho", 15, "showa", 1],
    ["1989-01-07", "showa", 64, "heisei", 1],
    ["2019-04-30", "heisei", 31, "reiwa", 1],
];
for (const [iso, previousEra, previousYear, nextEra, nextYear] of japaneseEraBoundaries) {
    const previous = PlainDate.from(iso).withCalendar("japanese");
    assert([previous.era, previous.eraYear], [previousEra, previousYear]);
    const next = previous.add({ days: 1 });
    assert([next.era, next.eraYear], [nextEra, nextYear]);
}
const heisei = PlainDate.from({ calendar: "japanese", era: "reiwa", eraYear: 1, month: 4, day: 30 });
assert([heisei.era, heisei.eraYear], ["heisei", 31]);
const reiwa = heisei.add({ days: 1 });
const japaneseFormatter = new Intl.DateTimeFormat("en-u-ca-japanese", {
    year: "numeric",
    month: "long",
    day: "numeric",
    timeZone: "UTC",
});
assert(japaneseFormatter.resolvedOptions().calendar, "japanese");
assert(japaneseFormatter.format(reiwa), "May 1, 1 Reiwa");
const eraParts = japaneseFormatter.formatRangeToParts(heisei, reiwa).filter(part => part.type === "era");
assert(eraParts.map(({ value, source }) => [value, source]), [["Heisei", "startRange"], ["Reiwa", "endRange"]]);

assert(calendars.includes("indian"));
const sakaNewYears = [
    ["1900-03-22", 1822, 30],
    ["2000-03-21", 1922, 31],
    ["2023-03-22", 1945, 30],
    ["2024-03-21", 1946, 31],
];
for (const [iso, year, daysInChaitra] of sakaNewYears) {
    const newYear = PlainDate.from({ calendar: "indian", era: "shaka", eraYear: year, monthCode: "M01", day: 1 });
    assert(newYear.withCalendar("iso8601").toString(), iso);
    const projected = PlainDate.from(iso).withCalendar("indian");
    assert(projected.equals(newYear));
    assert([projected.year, projected.era, projected.eraYear, projected.daysInMonth], [year, "shaka", year, daysInChaitra]);
    const previous = projected.subtract({ days: 1 });
    assert([previous.year, previous.month, previous.day], [year - 1, 12, 30]);
}
const chaitra = PlainDate.from("2024-03-21").withCalendar("indian");
const sakaFormatter = new Intl.DateTimeFormat("en-u-ca-indian", {
    dateStyle: "long", timeZone: "UTC",
});
assert(sakaFormatter.format(chaitra), "Chaitra 1, 1946 Śaka");
assert(sakaFormatter.formatToParts(chaitra).find(part => part.type === "era").value, "Śaka");

assert(calendars.includes("persian"));
const persianNewYears = [
    ["2024-03-20", 1403, 29],
    ["2025-03-21", 1404, 30],
    ["2026-03-21", 1405, 29],
    ["2124-03-20", 1503, 29],
];
for (const [iso, year, previousEsfandLength] of persianNewYears) {
    const newYear = PlainDate.from({ calendar: "persian", era: "ap", eraYear: year, monthCode: "M01", day: 1 });
    assert(newYear.withCalendar("iso8601").toString(), iso);
    assert(PlainDate.from(iso).withCalendar("persian").equals(newYear));
    const previous = newYear.subtract({ days: 1 });
    assert([previous.year, previous.month, previous.day], [year - 1, 12, previousEsfandLength]);
}
const nowruz = PlainDate.from("2025-03-21").withCalendar("persian");
const persianFormatter = new Intl.DateTimeFormat("en-u-ca-persian", {
    timeZone: "UTC", year: "numeric", month: "long", day: "numeric",
});
assert(persianFormatter.format(nowruz), "Farvardin 1, 1404 AP");
assert(persianFormatter.formatToParts(nowruz).find(part => part.type === "era").value, "AP");

if (arithmetic) {
    const umalqura = "islamic-umalqura";
    const ramadan = PlainDate.from({ calendar: umalqura, era: "ah", eraYear: 1445, monthCode: "M09", day: 1 });
    assert(ramadan.withCalendar("iso8601").toString(), "2024-03-11");
    assert(PlainDate.from("2024-03-11").withCalendar(umalqura).equals(ramadan));
    assert(ramadan.daysInMonth, 30);
    for (const year of [1299, 1601]) {
        const fields = { year, month: 1, day: 1 };
        const fallback = PlainDate.from({ ...fields, calendar: "islamic-civil" });
        assert(PlainDate.from({ ...fields, calendar: umalqura }).withCalendar("islamic-civil").equals(fallback));
    }
    const fmt = new Intl.DateTimeFormat("en-u-ca-islamic-umalqura", { dateStyle: "long", timeZone: "UTC" });
    assert(fmt.format(ramadan), "Ramadan 1, 1445 AH");
    assert(fmt.formatToParts(ramadan).find(part => part.type === "era").value, "AH");
}

const { PlainMonthDay } = Temporal;
if (arithmetic) {
    for (const [calendar, monthCode, day, reference] of [
        ["coptic", "M13", 6, "1971-09-11"],
        ["ethiopic", "M13", 6, "1971-09-11"],
        ["ethioaa", "M13", 6, "1971-09-11"],
        ["islamic-civil", "M12", 30, "1971-02-26"],
        ["islamic-tbla", "M12", 30, "1971-02-25"],
    ]) {
        const text = `${reference}[u-ca=${calendar}]`;
        const date = PlainDate.from(text);
        const monthDay = PlainMonthDay.from({ calendar, monthCode, day });
        assert(monthDay.toString(), text);
        assert(date.toPlainMonthDay().equals(monthDay));
        assert(PlainMonthDay.from(date.toPlainDateTime()).equals(monthDay));
        assert(PlainMonthDay.from(date.toZonedDateTime("UTC")).equals(monthDay));
        assert(PlainMonthDay.from(text).equals(monthDay));
        assert(monthDay.with({ day: day + 1 }).equals(monthDay));
        assertThrows(RangeError, () => monthDay.with({ day: day + 1 }, { overflow: "reject" }));
    }
    const copticLeapDay = PlainMonthDay.from({ calendar: "coptic", monthCode: "M13", day: 6 });
    assert(copticLeapDay.with({ year: 1740 }).day, 5);
    assertThrows(TypeError, () => copticLeapDay.with({ month: 13 }));
}

for (const calendar of ["chinese", "dangi"]) {
    if (!arithmetic) {
        assertThrows(RangeError, () => PlainDate.from("2025-07-25").withCalendar(calendar));
        continue;
    }
    const start = PlainDate.from("2025-07-25").withCalendar(calendar);
    assert([start.year, start.month, start.monthCode, start.day], [2025, 7, "M06L", 1]);
    assert(PlainDate.from({ calendar, year: 2025, monthCode: "M06L", day: 1 }).equals(start));
    assert(start.subtract({ months: 1 }).monthCode, "M06");
    assert(start.add({ months: 1 }).monthCode, "M07");

    const regular = PlainDate.from({ calendar, year: 2020, monthCode: "M04", day: 1 });
    const leap = PlainDate.from({ calendar, year: 2020, monthCode: "M04L", day: 1 });
    const options = { calendar, timeZone: "UTC", year: "numeric", month: "long", day: "numeric" };
    const formatter = new Intl.DateTimeFormat("en", { ...options, era: "long" });
    const leapParts = formatter.formatToParts(leap);
    const valueOf = (parts, type) => parts.find(part => part.type === type)?.value;
    assert(valueOf(leapParts, "relatedYear"), "2020");
    assert(valueOf(leapParts, "yearName"), "geng-zi");
    assert(valueOf(leapParts, "era"), undefined);
    assert(valueOf(leapParts, "month"), "Fourth Monthbis");
    assert(leapParts.map(part => part.value).join(""), formatter.format(leap));
    assert(leap.toLocaleString("en", { ...options, timeZone: undefined }), "Fourth Monthbis 1, 2020(geng-zi)");

    const range = formatter.formatRangeToParts(regular, leap);
    assert(range.find(part => part.type === "month" && part.source === "startRange").value, "Fourth Month");
    assert(range.find(part => part.type === "month" && part.source === "endRange").value, "Fourth Monthbis");
    assert(range.map(part => part.value).join(""), formatter.formatRange(regular, leap));
    assert(formatter.formatRangeToParts(leap, leap).every(part => part.source === "shared"));

    const numeric = new Intl.DateTimeFormat("en", { ...options, month: "2-digit", numberingSystem: "arab" });
    assert(valueOf(numeric.formatToParts(leap), "month"), "٠٤bis");
    assert(valueOf(numeric.formatToParts(leap), "relatedYear"), "٢٠٢٠");
    const lunarNewYear = Date.parse("2021-02-12T00:30Z");
    assert(valueOf(formatter.formatToParts(lunarNewYear), "relatedYear"), "2021");
    const west = new Intl.DateTimeFormat("en", { ...options, timeZone: "-01:00" });
    assert(valueOf(west.formatToParts(lunarNewYear), "relatedYear"), "2020");

    for (const year of [-250000, 1898, 1899, 2101, 2102, 250000]) {
        const date = new PlainDate(year, 2, 1, calendar);
        const rebuilt = PlainDate.from({ calendar, year: date.year, monthCode: date.monthCode, day: date.day },
            { overflow: "reject" });
        assert(rebuilt.equals(date));
        const monthStart = date.with({ day: 1 });
        assert(monthStart.add({ months: 36 }).subtract({ months: 36 }).equals(monthStart));
    }
}
if (arithmetic) {
    const date = PlainDate.from("2012-05-23");
    assert(date.withCalendar("chinese").monthCode, "M04L");
    assert(date.withCalendar("dangi").monthCode, "M04");
}

const instant = Instant.from("2024-03-01T00:00:00Z");
const formatter = new Intl.DateTimeFormat("en-US", {
    timeZone: "UTC",
    year: "numeric",
    month: "numeric",
    day: "numeric",
});
assert(formatter.format(instant), formatter.format(new Date(instant.epochMilliseconds)));
assert(formatter.formatRangeToParts(instant, instant.add({ hours: 24 })).some(part => part.source === "endRange"));
assertThrows(TypeError, () => formatter.format(instant.toZonedDateTimeISO("UTC")));
assert(new Intl.DateTimeFormat("en-US", { timeZone: "+10:00", hour: "numeric", hourCycle: "h23" })
    .formatToParts(new PlainTime(15)).find(part => part.type === "hour").value, "15");
