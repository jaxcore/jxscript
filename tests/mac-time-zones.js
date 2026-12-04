// Run in the macOS bilingual QuickJS build under multiple process time zones.
function equal(actual, expected) {
    if (actual !== expected) throw new Error(JSON.stringify(actual) + " differs from " + JSON.stringify(expected));
}
const local = new Intl.DateTimeFormat("en").resolvedOptions().timeZone;
const clock = timeZone => new Intl.DateTimeFormat("en",{timeZone,hourCycle:"h23",hour:"2-digit",minute:"2-digit"});
const toronto = clock("america/toronto"), paris = clock("EUROPE/PARIS");
equal(toronto.resolvedOptions().timeZone,"America/Toronto");
for (const [iso,ca,fr] of [
    ["2024-03-10T06:59Z","01:59","07:59"],["2024-03-10T07:00Z","03:00","08:00"],
    ["2024-03-31T00:59Z","20:59","01:59"],["2024-03-31T01:00Z","21:00","03:00"],
    ["2024-10-27T01:00Z","21:00","02:00"],["2024-11-03T05:59Z","01:59","06:59"],
    ["2024-11-03T06:00Z","01:00","07:00"],
    ["2050-07-01T12:00Z","08:00","14:00"],["2050-01-01T12:00Z","07:00","13:00"]
]) {
    const t = Date.parse(iso);
    equal(toronto.format(t),ca);
    equal(paris.format(t),fr);
    equal(toronto.format(t),ca);
}
equal(clock("asia/KATHMANDU").format(Date.UTC(2025,0,1)),"05:45");
equal(clock("asia/calcutta").resolvedOptions().timeZone,"Asia/Calcutta");
equal(clock("US/Eastern").format(Date.UTC(2024,6,1)),"20:00");
const fold = new Intl.DateTimeFormat("fr-CA",{timeZone:"America/Toronto",hour:"numeric",minute:"numeric",timeZoneName:"shortOffset"});
const labels = fold.formatRangeToParts(Date.parse("2024-11-03T05:30Z"),Date.parse("2024-11-03T06:30Z")).filter(p=>p.type==="timeZoneName");
equal(labels.map(p=>p.value).join("/"),"UTC−4/UTC−5");
equal(labels.map(p=>p.source).join("/"),"startRange/endRange");
for (const zone of ["America/Missing","America/Toronto\u0000","Asia/Kolkata","../zone.tab"]) {
    let rejected = false;
    try { clock(zone); } catch (e) { rejected = e instanceof RangeError; }
    equal(rejected,true);
}
equal(new Intl.DateTimeFormat("en").resolvedOptions().timeZone,local);
