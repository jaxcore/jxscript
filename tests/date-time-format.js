// Run with the bilingual profile. UTC expectations are independent of the host.
const DT = Intl.DateTimeFormat;
const instant = new Date("2024-02-29T00:05:06Z");
function equal(a,b) {
    if (!Object.is(a,b)) throw new Error(JSON.stringify(a)+" differs from "+JSON.stringify(b));
}
function throws(type,f) {
    try { f(); } catch(e) { if(e instanceof type) return; throw e; }
    throw new Error("Expected "+type.name);
}
const utc = {timeZone:"UTC"};
equal(new DT("en",utc).format(instant),"2/29/2024");
equal(DT(["de","en-CA"],utc).format(instant),"2024-02-29");
equal(instant.toLocaleDateString("fr",utc),"29/02/2024");
equal(instant.toLocaleString("fr-CA",utc),"2024-02-29 00 h 05 min 06 s");
equal(instant.toLocaleTimeString("en-CA",utc),"12:05:06 a.m.");
equal(new DT("en",{...utc,timeStyle:"short"}).format(Date.parse("2024-02-29T12:05:06Z")),"12:05 PM");
equal(new DT("fr",{...utc,dateStyle:"full",timeStyle:"full"}).format(instant),
      "jeudi 29 février 2024 à 00:05:06 temps universel coordonné");
equal(instant.toLocaleDateString("en-CA",{timeZone:"-05:00"}),"2024-02-28");
equal(instant.toLocaleTimeString("en",{timeZone:"+05:30",hour:"2-digit",hourCycle:"h23",minute:"numeric"}),"05:35");
const f = DT("fr-CA",{...utc,weekday:"long",month:"long",day:"numeric"});
equal(f.format(instant),"jeudi 29 février");
equal(f.format,f.format);
equal(f.resolvedOptions().timeZone,"UTC");
equal(f.resolvedOptions().calendar,"gregory");
f.resolvedOptions().locale="en";
equal(f.resolvedOptions().locale,"fr-CA");
equal(typeof f.format(),"string");
throws(RangeError,()=>f.format(NaN));
throws(RangeError,()=>DT("en",{timeZone:"Invalid/Timezone"}));
throws(TypeError,()=>DT("en",{dateStyle:"long",year:"numeric"}));
throws(TypeError,()=>instant.toLocaleTimeString("en",{dateStyle:"short"}));
throws(TypeError,()=>instant.toLocaleDateString("en",{timeStyle:"medium"}));
throws(TypeError,()=>Date.prototype.toLocaleString.call({}));
throws(TypeError,()=>DT.prototype.resolvedOptions.call({}));
equal(new Date(NaN).toLocaleString("??"),"Invalid Date");
const ns = globalThis.Intl;
try {
    delete globalThis.Intl;
    equal(instant.toLocaleDateString("fr",utc),"29/02/2024");
} finally {
    Object.defineProperty(globalThis,"Intl",{value:ns,writable:true,configurable:true});
}
// Run under TZ=America/Toronto to exercise the actual host transition rules.
if (DT().resolvedOptions().timeZone === "America/Toronto") {
    const clock = DT("en-CA",{hourCycle:"h23",hour:"2-digit",minute:"2-digit"});
    equal(clock.format(new Date("2024-03-10T06:59:00Z")),"01:59");
    equal(clock.format(new Date("2024-03-10T07:00:00Z")),"03:00");
    equal(clock.format(new Date("2024-11-03T06:00:00Z")),"01:00");
    equal(new Date("2024-01-01T02:00:00Z").toLocaleDateString("en-CA"),"2023-12-31");
}
equal(DT("en",{timeZone:"+01:00",year:"numeric"}).format(8640000000000000),"275760");

const inheritedYear = Object.create({year: "2-digit", timeZone: "UTC"});
equal(instant.toLocaleDateString("en", inheritedYear), "24");
Object.defineProperty(Object.prototype, "year", {
    configurable: true, get() { throw new Error("unexpected options lookup"); }
});
try {
    equal(DT("en", undefined).resolvedOptions().year, "numeric");
    equal(instant.toLocaleDateString("en"), DT("en").format(instant));
} finally {
    delete Object.prototype.year;
}

// Quoted pattern text and adjacent spaces belong to a single literal part.
const frenchParts = DT("fr-CA",{...utc,timeStyle:"medium"}).formatToParts(instant);
equal(JSON.stringify(frenchParts),JSON.stringify([
    {type:"hour",value:"00"},{type:"literal",value:" h "},
    {type:"minute",value:"05"},{type:"literal",value:" min "},
    {type:"second",value:"06"},{type:"literal",value:" s"}
]));
equal(DT.supportedLocalesOf(["de","fr-FR","en-CA"]).join(","),"fr-FR,en-CA");
throws(TypeError,()=>DT.prototype.formatToParts.call({}));
for (const locale of ["en","en-CA","fr","fr-CA"]) {
    for (const dateStyle of ["short","medium","long","full"]) {
        for (const timeStyle of ["short","medium","long","full"]) {
            for (const timeZone of ["UTC","-05:30","+09:45"]) {
                const formatter = DT(locale,{dateStyle,timeStyle,timeZone});
                for (const stamp of [0,+instant,-1]) {
                    const parts = formatter.formatToParts(stamp);
                    equal(parts.map(p=>p.value).join(""),formatter.format(stamp));
                    equal(parts.some((p,i)=>p.type==="literal" && parts[i-1]?.type==="literal"),false);
                }
            }
        }
    }
}

// The fraction is truncated, and noon depends on the fields that are displayed.
for (const [locale,decimal] of [["en","."],["en-CA","."],["fr",","],["fr-CA",","]]) {
    for (const precision of [1,2,3]) {
        const dt = DT(locale,{...utc,second:"numeric",fractionalSecondDigits:precision});
        const expected = "567".slice(0,precision);
        equal(dt.format(1567),"1"+decimal+expected);
        equal(dt.formatToParts(1567).find(p=>p.type==="fractionalSecond").value,expected);
    }
}
equal(DT("en",{...utc,fractionalSecondDigits:3}).format(-5),"995");
throws(RangeError,()=>DT("en",{fractionalSecondDigits:0}));
throws(RangeError,()=>DT("en",{fractionalSecondDigits:4}));
throws(TypeError,()=>DT("en",{fractionalSecondDigits:2,timeStyle:"short"}));
for (const [locale,width,hour,label] of [
    ["en","narrow",12,"n"],["en","short",21,"at night"],["en-CA","narrow",18,"eve"],
    ["fr","narrow",3,"matin"],["fr","narrow",4,"mat."],["fr-CA","long",13,"de l’après-midi"]
]) {
    const formatter = DT(locale,{...utc,dayPeriod:width});
    equal(JSON.stringify(formatter.formatToParts(hour*3600000)),JSON.stringify([{type:"dayPeriod",value:label}]));
}
const offsetPeriod = DT("en",{timeZone:"+01:00",hour:"numeric",minute:"numeric",dayPeriod:"short"});
equal(offsetPeriod.format(11*3600000+59999),"12:00 noon");
equal(offsetPeriod.format(11*3600000+60000),"12:01 in the afternoon");
const twentyFour = DT("en",{...utc,dayPeriod:"short",hour:"numeric",hourCycle:"h23"});
equal(twentyFour.formatToParts(0).some(p=>p.type==="dayPeriod"),false);
equal(twentyFour.resolvedOptions().dayPeriod,undefined);

const startAD = Date.parse("0001-01-01T00:00:00Z");
for (const locale of ["en","en-CA","fr","fr-CA"]) {
    const french = locale.startsWith("fr");
    for (const [era,bc,ad] of [
        ["short",french ? "av. J.-C." : "BC",french ? "ap. J.-C." : "AD"],
        ["long",french ? "avant Jésus-Christ" : "Before Christ",french ? "après Jésus-Christ" : "Anno Domini"],
        ["narrow",french ? "av. J.-C." : "B",french ? "ap. J.-C." : "A"]
    ]) {
        for (const [zone,stamp,label] of [["UTC",startAD-1,bc],["UTC",startAD,ad],
            ["-01:00",startAD,bc],["+01:00",startAD-1,ad]]) {
            const formatter = DT(locale,{timeZone:zone,year:"numeric",era});
            equal(formatter.resolvedOptions().era,era);
            equal(formatter.format(stamp),"1 " + label);
            equal(formatter.formatToParts(stamp)[2].type,"era");
        }
    }
}
equal(DT("en-CA",{...utc,era:"short"}).format(instant),"2/29/2024 AD");
equal(DT("fr-CA",{...utc,era:"short"}).format(instant),"2024-02-29 ap. J.-C.");

const june3 = Date.UTC(2024,5,3), june5 = Date.UTC(2024,5,5);
for (const [locale,expected] of [["en","Jun 3 – 5, 2024"],["en-CA","Jun 3–5, 2024"],
    ["fr","3–5 juin 2024"],["fr-CA","3–5 juin 2024"]]) {
    const f = DT(locale,{...utc,year:"numeric",month:"short",day:"numeric"});
    const parts = f.formatRangeToParts(june3,june5);
    equal(f.formatRange(june3,june5),expected);
    equal(parts.map(p=>p.value).join(""),expected);
    equal(parts.find(p=>p.type==="month").source,"shared");
    equal(parts.find(p=>p.type==="day" && p.source==="endRange").value,"5");
    equal(f.formatRangeToParts(june3,june3+1).every(p=>p.source==="shared"),true);
    const eras = DT(locale,{...utc,year:"numeric",era:"long"})
        .formatRangeToParts(startAD-1,startAD).filter(p=>p.type==="era");
    equal(eras.length,2);
    equal(eras[0].source,"startRange");
    equal(eras[1].source,"endRange");
}
const rangeClock = DT("en",{timeZone:"+01:00",hour:"numeric",minute:"numeric"});
equal(rangeClock.formatRangeToParts(june3-7200000,june3).filter(p=>p.type==="day").length,2);
const rangeDates = DT("en",{...utc,dateStyle:"medium"});
throws(TypeError,()=>rangeDates.formatRange(june3));
throws(RangeError,()=>rangeDates.formatRangeToParts(june3,Infinity));

for (const base of ["en","en-CA","fr","fr-CA"]) {
    for (const [cycle,midnight,noon] of [["h11",0,0],["h12",12,12],["h23",0,12],["h24",24,12]]) {
        const tag = base + "-u-hc-" + cycle;
        const different = cycle === "h11" ? "h23" : "h11";
        for (const opts of [{hour:"numeric"},{timeStyle:"short"},{timeStyle:"full"}]) {
            const f = DT(tag,{...utc,...opts});
            equal(f.resolvedOptions().locale,tag);
            equal(f.resolvedOptions().hourCycle,cycle);
            equal(+f.formatToParts(0).find(p=>p.type==="hour").value,midnight);
            equal(+f.formatToParts(12*3600000).find(p=>p.type==="hour").value,noon);
            equal(DT(tag,{...opts,hourCycle:cycle}).resolvedOptions().locale,tag);
            equal(DT(tag,{...opts,hourCycle:different}).resolvedOptions().locale,base);
            for (const hour12 of [true,false]) {
                const r = DT(tag,{...opts,hour12,hourCycle:different}).resolvedOptions();
                equal(r.hourCycle,hour12 ? "h12" : "h23");
                equal(r.locale,base);
            }
        }
        equal(DT(tag,utc).resolvedOptions().hourCycle,undefined);
        equal(DT(tag,utc).resolvedOptions().locale,tag);
    }
}
equal(DT(["xx-u-hc-h11","fr-CA-u-hc-h24-nu-latn"],{hour:"numeric"}).resolvedOptions().hourCycle,"h24");
equal(DT("en-u-hc-h24-extra",{hour:"numeric"}).resolvedOptions().hourCycle,"h12");
equal(DT("en-x-hc-h24",{hour:"numeric"}).resolvedOptions().locale,"en");
throws(RangeError,()=>DT("en",{hour12:true,hourCycle:"invalid"}));
const midnightRange = DT("en-u-hc-h11",{...utc,hour:"2-digit",minute:"numeric"});
equal(midnightRange.formatRangeToParts(23*3600000,24*3600000)
    .find(p=>p.type==="hour" && p.source==="endRange").value,"0");
equal(new Date(0).toLocaleTimeString("en-u-hc-h24",{...utc,hour:"numeric"}),"24");

const arabicClock = DT("en-u-hc-h23-nu-arab",{
    timeZone:"+03:30",hour:"2-digit",minute:"2-digit",second:"2-digit",
    fractionalSecondDigits:3,timeZoneName:"longOffset"
});
equal(arabicClock.format(789),"٠٣:٣٠:٠٠٫٧٨٩ GMT+٠٣:٣٠");
equal(arabicClock.resolvedOptions().locale,"en-u-hc-h23-nu-arab");
equal(arabicClock.resolvedOptions().timeZone,"+03:30");
equal(DT("fr-u-nu-arab",{numberingSystem:"invalid"}).resolvedOptions().locale,"fr-u-nu-arab");
equal(DT("en-u-hc-h24-nu-arab",{numberingSystem:"hanidec"}).resolvedOptions().locale,"en-u-hc-h24");
equal(new Date(0).toLocaleDateString("fr-CA-u-nu-hanidec",utc),"一九七〇-〇一-〇一");
const boldDigits = DT("en",{...utc,numberingSystem:"mathbold",second:"numeric",fractionalSecondDigits:2});
equal(boldDigits.formatToParts(7).find(p=>p.type==="fractionalSecond").value,"𝟎𝟎");
const devanagariRange = DT("en-u-nu-deva",{...utc,dateStyle:"long"});
equal(devanagariRange.formatRange(june3,june5),"June ३ – ५, २०२४");
equal(devanagariRange.formatRangeToParts(june3,june5).find(p=>p.source==="endRange").value,"५");

for (const [input,id] of [["-00","+00:00"],["-0000","+00:00"],["-00:01","-00:01"],
    ["gMt","GMT"],["eTc/GmT","Etc/GMT"],["etc/utc","Etc/UTC"],["etc/gmt+12","Etc/GMT+12"]])
    equal(DT("en",{timeZone:input}).resolvedOptions().timeZone,id);
for (const z of ["Etc/GMT+13","Etc/GMT-15","Etc/GMT+03","Etc/GMT+5:30","+24","+00:60"])
    throws(RangeError,()=>DT("en",{timeZone:z}));
const newYear = Date.UTC(2025,0,1);
for (const [id,date] of [["Etc/GMT+12","2024-12-31"],["Etc/GMT-14","2025-01-01"]])
    equal(DT("fr-CA",{timeZone:id}).format(newYear-3600000),date);
for (const [locale,zone,style,label] of [
    ["en","Etc/UTC","long","Coordinated Universal Time"],
    ["en","Etc/GMT-14","shortGeneric","GMT+14"],
    ["en","Etc/GMT+12","longGeneric","GMT-12:00"],
    ["fr","-00","longGeneric","heure moyenne de Greenwich"],
    ["fr-CA-u-nu-arab","-03:30","shortGeneric","UTC−٣:٣٠"],
    ["en-u-nu-deva","Etc/UTC","longOffset","GMT+००:००"]
]) {
    const f = DT(locale,{timeZone:zone,hour:"numeric",timeZoneName:style});
    equal(f.resolvedOptions().timeZoneName,style);
    equal(f.formatToParts(newYear).find(p=>p.type==="timeZoneName").value,label);
}

for (const locale of ["en","en-CA","fr","fr-CA"]) {
    const isoTag = locale+"-u-ca-iso8601";
    const iso = DT(isoTag,utc);
    equal(iso.resolvedOptions().calendar,"iso8601");
    equal(iso.resolvedOptions().locale,isoTag);
    equal(iso.format(instant),"2024-02-29");
    equal(instant.toLocaleDateString(locale,{...utc,calendar:"ISO8601"}),"2024-02-29");
    equal(iso.formatRange(june3,june5),"2024-06-03 – 2024-06-05");
    equal(DT(isoTag,{calendar:"gregory"}).resolvedOptions().locale,locale);
    equal(DT(isoTag,{calendar:"invalid"}).resolvedOptions().locale,isoTag);
    equal(DT(locale+"-u-ca-unknown",{calendar:"invalid"}).resolvedOptions().calendar,"gregory");
    equal(DT(locale+"-u-ca-gregory",utc).format(instant),DT(locale,utc).format(instant));
}
const isoCombined = DT("en-u-nu-arab-hc-h23-ca-iso8601",utc);
equal(isoCombined.resolvedOptions().locale,"en-u-ca-iso8601-hc-h23-nu-arab");
equal(isoCombined.format(instant),"٢٠٢٤-٠٢-٢٩");
equal(DT("en-u-ca-iso8601",{timeZone:"-01:00"}).format(startAD),"1-12-31");
const isoEras = DT("en-u-ca-iso8601",{...utc,era:"short",year:"numeric"});
equal(isoEras.format(startAD-1),"BC 1");
equal(isoEras.format(startAD),"AD 1");
equal(isoEras.formatRangeToParts(startAD-1,startAD).filter(p=>p.type==="era").length,2);
throws(RangeError,()=>DT("en",{calendar:"iso_8601"}));
