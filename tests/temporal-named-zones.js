import { assert, assertThrows } from "./assert.js";

const { Duration, Instant, ZonedDateTime } = Temporal;
const gap = "2024-03-10T02:30[america/new_york]";
assert(ZonedDateTime.from(gap, { disambiguation: "earlier" }).toString(),
       "2024-03-10T01:30:00-05:00[America/New_York]");
assert(ZonedDateTime.from(gap).toString(),
       "2024-03-10T03:30:00-04:00[America/New_York]");
assertThrows(RangeError, () => ZonedDateTime.from(gap, { disambiguation: "reject" }));

const fold = "2024-11-03T01:30[America/New_York]";
const first = ZonedDateTime.from(fold);
const second = ZonedDateTime.from(fold, { disambiguation: "later" });
assert(first.offset, "-04:00");
assert(second.offset, "-05:00");
assert(first.until(second).hours, 1);
assert(first.hoursInDay, 25);

const spring = ZonedDateTime.from("2024-03-09T12:00[America/New_York]");
const after = spring.add({ days: 1 });
assert(after.hoursInDay, 23);
assert(after.hour, 12);
assert(spring.add({ hours: 24 }).hour, 13);
assert(spring.until(after, { largestUnit: "day" }).days, 1);
assert(Duration.from("P1D").total({ unit: "hours", relativeTo: spring }), 23);
assert(Duration.compare("P1D", "PT23H", { relativeTo: spring }), 0);
assert(spring.getTimeZoneTransition("next").toInstant().toString(), "2024-03-10T07:00:00Z");
assert(after.getTimeZoneTransition("previous").toInstant().toString(), "2024-03-10T07:00:00Z");

const alias = spring.withTimeZone("us/eastern");
assert(alias.timeZoneId, "US/Eastern");
assert(alias.equals(spring), true);
assert(spring.withTimeZone("Etc/UTC").equals(spring.withTimeZone("UTC")), true);

const beforeJump = ZonedDateTime.from("2011-12-29T12:00[Pacific/Apia]");
assert(beforeJump.getTimeZoneTransition("next").toInstant().toString(), "2011-12-30T10:00:00Z");
assert(Instant.from("1900-01-01T00:00Z").toZonedDateTimeISO("Europe/Paris").offset, "+00:09:21");
assert(ZonedDateTime.from("2050-07-01T12:00[America/New_York]").offset, "-04:00");
