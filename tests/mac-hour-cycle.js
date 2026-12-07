// Run once per cycle, e.g. qjs tests/mac-hour-cycle.js -AppleLocale en_US@hours=h23
const expected = /@hours=(h11|h12|h23|h24)$/.exec(scriptArgs[scriptArgs.length-1])[1];
const utc = {timeZone:"UTC"};
function equal(actual,wanted) {
    if (actual !== wanted) throw Error(JSON.stringify(actual)+" differs from "+JSON.stringify(wanted));
}
for (const locales of [undefined,[]]) {
    const f = new Intl.DateTimeFormat(locales,{...utc,timeStyle:"short"});
    equal(f.resolvedOptions().hourCycle,expected);
    const twelve = expected === "h11" || expected === "h12";
    equal(f.resolvedOptions().hour12,twelve);
    const parts = f.formatToParts(15*3600000);
    equal(+parts.find(p=>p.type==="hour").value,twelve ? 3 : 15);
    equal(parts.some(p=>p.type==="dayPeriod"),twelve);
    equal(new Date(15*3600000).toLocaleTimeString(locales,{...utc,timeStyle:"short"}),f.format(15*3600000));
}
function cycle(locale,options) {
    return new Intl.DateTimeFormat(locale,{...utc,hour:"numeric",...options}).resolvedOptions().hourCycle;
}
equal(cycle("en",{}),"h12");
equal(cycle("fr-CA",{}),"h23");
equal(cycle("en-u-hc-h11",{}),"h11");
equal(cycle(undefined,{hourCycle:"h24"}),"h24");
equal(cycle(undefined,{hour12:false,hourCycle:"h12"}),"h23");
equal(new Intl.DateTimeFormat(undefined,utc).resolvedOptions().hourCycle,undefined);
