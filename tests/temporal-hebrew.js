import { assert, assertThrows } from "./assert.js";

const { Duration, PlainDate, PlainMonthDay, PlainYearMonth, ZonedDateTime } = Temporal;
const cal = "hebrew";
const options = { overflow: "reject" };
const adarI = PlainDate.from({ calendar: cal, year: 5784, monthCode: "M05L", day: 1 });
const adarII = adarI.add({ months: 1 });
assert(adarI.toString(), "2024-02-10[u-ca=hebrew]");
assert(adarI.month, 6);
assert(adarI.era, "am");
assert(adarI.daysInYear, 383);
assert(adarI.monthsInYear, 13);
assert(adarII.monthCode, "M06");
assert(adarII.month, 7);
assert(adarI.add({ years: 1 }).monthCode, "M06");
assertThrows(RangeError, () => adarI.add({ years: 1 }, options));
assertThrows(RangeError, () => adarI.toPlainYearMonth().add({ years: 1 }, options));
assertThrows(RangeError, () => PlainYearMonth.from("2024-02[u-ca=hebrew]"));

const newYear = PlainDate.from("2024-10-03[u-ca=hebrew]");
assert([newYear.year, newYear.month, newYear.day], [5785, 1, 1]);
assert(newYear.monthsInYear, 12);
assert(newYear.inLeapYear, false);
const monthDay = PlainMonthDay.from({ calendar: cal, monthCode: "M05L", day: 30 });
assert(monthDay.toString(), "1970-03-08[u-ca=hebrew]");
assert(monthDay.toPlainDate({ year: 5784 }).day, 30);
assert(PlainMonthDay.from(adarI).toString(), adarI.toPlainMonthDay().toString());

const lastNisan = PlainDate.from({ calendar: cal, year: 5783, monthCode: "M07", day: 30 });
const lastIyar = lastNisan.add({ months: 1 });
assert(lastNisan.until(lastIyar, { largestUnit: "months" }).toString(), "P29D");
assert(Duration.from("P13M").total({ unit: "years", relativeTo: adarI }), 1);
const zoned = ZonedDateTime.from("2024-02-10T12:00[UTC][u-ca=hebrew]");
assert(zoned.add({ months: 1 }).monthCode, "M06");

const fmt = new Intl.DateTimeFormat("en-u-ca-hebrew", { dateStyle: "long", timeZone: "UTC" });
assert(fmt.resolvedOptions().calendar, cal);
assert(Intl.supportedValuesOf("calendar").includes(cal));
assert(fmt.format(adarI), "1 Adar I 5784");
assert(fmt.format(new Date(Date.UTC(2024, 1, 10))), "1 Adar I 5784");
assert(fmt.format(adarII), "1 Adar II 5784");
assert(fmt.formatToParts(newYear).find(part => part.type === "year").value, "5785");
const range = fmt.formatRangeToParts(adarI, adarII);
assert(range.some(part => part.type === "month" && part.value === "Adar I" && part.source === "startRange"));
assert(range.some(part => part.type === "month" && part.value === "Adar II" && part.source === "endRange"));
assert(new Intl.DateTimeFormat("fr", { calendar: cal, month: "long", timeZone: "UTC" }).format(adarI), "adar I");
