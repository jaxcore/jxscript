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

const instant = Instant.from("2024-03-01T00:00:00Z");
const formatter = new Intl.DateTimeFormat("en-US", { timeZone: "UTC" });
assert(formatter.format(instant), formatter.format(new Date(instant.epochMilliseconds)));
assert(formatter.formatRangeToParts(instant, instant.add({ hours: 24 })).some(part => part.source === "endRange"));
assertThrows(TypeError, () => formatter.format(instant.toZonedDateTimeISO("UTC")));
assert(new Intl.DateTimeFormat("en-US", { timeZone: "+10:00", hour: "numeric", hourCycle: "h23" })
    .formatToParts(new PlainTime(15)).find(part => part.type === "hour").value, "15");
