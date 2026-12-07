// Bilingual profile. Expected strings include the actual CLDR spacing characters.
const NF = Intl.NumberFormat;
function equal(a,b) {
    if (!Object.is(a,b)) throw new Error(JSON.stringify(a) + " differs from " + JSON.stringify(b));
}
function throws(type,run) {
    try { run(); } catch (e) { if (e instanceof type) return; throw e; }
    throw new Error("Expected " + type.name);
}
const money = (locale,currency,extra) => NF(locale,{style:"currency",currency,...extra});
equal(NF("fr").format(12345.6789),"12\u202f345,679");
equal(NF("fr-CA").format(12345.6789),"12\u00a0345,679");
equal(NF(["zxx","FR-ca"]).resolvedOptions().locale,"fr-CA");
equal(NF("en-u-nu-latn").resolvedOptions().locale,"en-u-nu-latn");
equal(money("en-CA","usd").format(1.005),"US$1.01");
equal(money("fr-CA","CAD").format(-12.5),"-12,50\u00a0$");
equal(money("en","JPY").format(-1.5),"-¥2");
equal(money("en","KWD",{currencyDisplay:"code"}).format(1),"KWD\u00a01.000");
equal(money("en","CAD",{currencyDisplay:"code"}).format(Infinity),"CAD∞");
equal(NF("fr",{style:"percent"}).format(0.125),"13\u00a0%");
equal(NF("en",{minimumFractionDigits:2}).format(999.9999),"1,000.00");
equal(NF("en",{maximumFractionDigits:2}).format("-9007199254740993.125"),"-9,007,199,254,740,993.13");
equal(NF("en",{useGrouping:false}).format(12345678901234567890123456789n),"12345678901234567890123456789");
equal(NF("en").format(-0),"-0");
equal(NF("en",{signDisplay:"exceptZero"}).format(-0.00001),"0");
equal(NF("en",{minimumIntegerDigits:4}).format(1),"0,001");
const f = new NF("fr-CA");
equal(f.format,f.format);
equal(f.format.call(null,1.5),"1,5");
f.resolvedOptions().locale = "en";
equal(f.resolvedOptions().locale,"fr-CA");
throws(TypeError,()=>NF("en",{style:"currency"}));
throws(RangeError,()=>money("en","CA"));
throws(RangeError,()=>NF(["en","en--US"]));
throws(RangeError,()=>NF("en",{maximumFractionDigits:1,minimumFractionDigits:2}));
throws(RangeError,()=>NF("en",{notation:"unknown"}));
throws(TypeError,()=>NF.prototype.resolvedOptions.call({}));
throws(TypeError,()=>f.format(Symbol()));

// Numeric prototype methods must unbox the receiver before reading options.
for (const locale of ["en","en-CA","fr","fr-CA"]) {
    for (const opts of [{},{style:"percent"},{style:"currency",currency:"CAD"},{useGrouping:false}]) {
        const formatter = new NF(locale,opts);
        for (const value of [-0,NaN,Infinity,-1234.5678,0.125,0n,-98765432109876543210987654321n]) {
            equal(value.toLocaleString(locale,opts),formatter.format(value));
            const boxed = Object(value);
            boxed.valueOf = () => { throw new Error("receiver must be unboxed internally"); };
            equal(boxed.toLocaleString(locale,opts),formatter.format(value));
        }
    }
}
const numMethod = Number.prototype.toLocaleString;
const bigMethod = BigInt.prototype.toLocaleString;
equal(numMethod.length,0);
equal(bigMethod.length,0);
const unreadable = {get style(){ throw new Error("options read before receiver"); }};
throws(TypeError,()=>numMethod.call(1n,"en",unreadable));
throws(TypeError,()=>bigMethod.call(1,"en",unreadable));
throws(TypeError,()=>bigMethod.call({valueOf(){return 1n;}}));
throws(RangeError,()=>(1).toLocaleString("en--CA"));
throws(TypeError,()=>(1n).toLocaleString("en",{style:"currency"}));
const formatProperty = Object.getOwnPropertyDescriptor(NF.prototype,"format");
const namespace = globalThis.Intl;
try {
    Object.defineProperty(NF.prototype,"format",{get(){throw new Error("public getter invoked");},configurable:true});
    namespace.NumberFormat = null;
    delete globalThis.Intl;
    equal((1234.5).toLocaleString("fr-CA"),"1\u00a0234,5");
    equal((1234n).toLocaleString("en"),"1,234");
} finally {
    Object.defineProperty(NF.prototype,"format",formatProperty);
    namespace.NumberFormat = NF;
    Object.defineProperty(globalThis,"Intl",{value:namespace,writable:true,configurable:true});
}

// Explicit options use ordinary property lookup, even when the options inherit
// from another object. Omitted options start with an empty internal record.
const inheritedDigits = Object.create({maximumFractionDigits: 1});
equal((1.23).toLocaleString("en", inheritedDigits), "1.2");
Object.defineProperty(Object.prototype, "maximumFractionDigits", {
    configurable: true, get() { throw new Error("unexpected options lookup"); }
});
try {
    equal(NF("en", undefined).format(1.23), "1.23");
    equal((1.23).toLocaleString("en"), "1.23");
    equal((12345n).toLocaleString("en"), "12,345");
} finally {
    delete Object.prototype.maximumFractionDigits;
}

const supported = NF.supportedLocalesOf;
equal(supported.length, 1);
equal(JSON.stringify(supported()), "[]");
equal(JSON.stringify(supported(["zxx", "fr-FR", "FR-fr", "en-GB"])), '["fr-FR","en-GB"]');
equal(supported("FR-latn-ca-u-NU-LATN-ca-gregory")[0], "fr-Latn-CA-u-ca-gregory-nu-latn");
equal(supported("en-x-FR")[0], "en-x-fr");
equal(supported({1:{toString(){return "EN-ca";}},length:2},{localeMatcher:"lookup"})[0], "en-CA");
equal(supported("zxx").length, 0);
throws(RangeError,()=>supported(["en","fr--CA"]));
throws(TypeError,()=>supported([3]));
throws(TypeError,()=>supported("en",null));
throws(RangeError,()=>supported("en",{localeMatcher:"unknown"}));
const order = [];
supported([{toString(){order.push("tag");return "en";}}],{get localeMatcher(){order.push("matcher");return "best fit";}});
equal(order.join(","),"tag,matcher");
equal(supported("fr-250")[0],"fr-FR");
equal(supported("eng-124")[0],"en-CA");
equal(NF("fr-124").resolvedOptions().locale,"fr-CA");
equal(JSON.stringify(supported(["fra","fre","FR"])),'["fr"]');

const partsFormatter = money("fr-CA","CAD");
const expectedParts = [
    {type:"minusSign",value:"-"}, {type:"integer",value:"1"},
    {type:"group",value:"\u00a0"}, {type:"integer",value:"234"},
    {type:"decimal",value:","}, {type:"fraction",value:"50"},
    {type:"literal",value:"\u00a0"}, {type:"currency",value:"$"}
];
equal(JSON.stringify(partsFormatter.formatToParts(-1234.5)),JSON.stringify(expectedParts));
for (const locale of ["en","fr","en-CA","fr-CA"]) {
    for (const options of [{},{style:"percent",signDisplay:"always"},
                           {style:"currency",currency:"CAD",currencyDisplay:"code"}]) {
        const formatter = NF(locale, options);
        for (const value of [undefined,-0,NaN,Infinity,-Infinity,1.005,"-9007199254740993.125",12345678901234567890n]) {
            equal(formatter.formatToParts(value).map(part=>part.value).join(""), formatter.format(value));
        }
    }
}
let conversions = 0;
partsFormatter.formatToParts({valueOf(){ conversions++; return 123; }});
equal(conversions,1);
const altered = partsFormatter.formatToParts(-1234.5);
altered[0].value = "changed";
equal(partsFormatter.formatToParts(-1234.5)[0].value,"-");
throws(TypeError,()=>NF.prototype.formatToParts.call({},123));

// Cash rounding uses the decimal input, including the tie's sign and parity.
const cashOptions = {style:"currency",currency:"CAD",roundingIncrement:5,roundingMode:"halfEven"};
const cash = NF("en-CA",cashOptions);
equal(cash.format("1.025"),"$1.00");
equal(cash.format("-1.075"),"-$1.10");
equal(cash.format("100000000000000001.025000000000000001"),"$100,000,000,000,000,001.05");
equal(cash.format("9999999999999.999"),"$10,000,000,000,000.00");
equal(cash.formatToParts("9999999999999.999").map(p=>p.value).join(""),cash.format("9999999999999.999"));
equal(NF("en",{roundingIncrement:5}).format(12),"10");
equal(NF("en",{minimumFractionDigits:1,roundingIncrement:5}).format(1.25),"1.5");
for (const [roundingMode,positive,negative] of [
    ["ceil","3","-2"],["floor","2","-3"],["expand","3","-3"],["trunc","2","-2"],
    ["halfCeil","3","-2"],["halfFloor","2","-3"],["halfExpand","3","-3"],
    ["halfTrunc","2","-2"],["halfEven","2","-2"]
]) {
    const rounded=NF("en",{maximumFractionDigits:0,roundingMode});
    equal(rounded.format(2.5),positive);
    equal(rounded.format(-2.5),negative);
}
const sig = {minimumSignificantDigits:3,maximumSignificantDigits:3};
equal(NF("en",sig).format(0),"0.00");
equal(NF("en",sig).format("0.009995"),"0.0100");
equal((99999999999999999999n).toLocaleString("en",{...sig,useGrouping:false}),"100000000000000000000");
equal(NF("fr",{...sig,style:"percent"}).format("0.012345"),"1,23\u00a0%");
equal(NF("en",{...sig,trailingZeroDisplay:"stripIfInteger"}).format(9.999),"10");
const mixed = {minimumFractionDigits:2,maximumFractionDigits:2,maximumSignificantDigits:3};
equal(NF("en",{...mixed,roundingPriority:"morePrecision"}).format(1),"1");
equal(NF("en",{...mixed,roundingPriority:"lessPrecision"}).format(1),"1.00");
equal("maximumFractionDigits" in NF("en",sig).resolvedOptions(),false);
throws(TypeError,()=>NF("en",{roundingIncrement:5,maximumSignificantDigits:3}));
throws(RangeError,()=>NF("en",{roundingIncrement:5,minimumFractionDigits:1,maximumFractionDigits:2}));

// Rounding across notation boundaries must reformat the original digits.
equal(NF("en",{notation:"compact"}).format(999999),"1M");
equal(NF("en",{notation:"scientific",maximumFractionDigits:2}).format("9.995"),"1E1");
equal(NF("en",{notation:"engineering",maximumFractionDigits:0}).format("0.9999"),"1E0");
equal(NF("en",{notation:"engineering"}).format(-0),"-0E0");
equal(NF("fr",{notation:"compact",compactDisplay:"long"}).format(1000),"mille");
equal(NF("fr",{notation:"compact",compactDisplay:"long"}).format(1200),"1,2 millier");
equal(NF("fr-CA",{notation:"compact",compactDisplay:"long"}).format(1000),"1 mille");
equal((1000000000n).toLocaleString("fr-CA",{notation:"compact"}),"1\u00a0G");
equal(NF("en",{notation:"scientific"}).formatToParts(-0.00012).map(p=>p.type).join(","),
    "minusSign,integer,decimal,fraction,exponentSeparator,exponentMinusSign,exponentInteger");
equal(NF("fr",{notation:"compact",compactDisplay:"long"}).formatToParts(1000)[0].type,"compact");
throws(RangeError,()=>NF("en",{compactDisplay:"unknown"}));

// Validate labels, plural selection after rounding, and exact CLDR spacing.
const unitFormat = (locale,unit,unitDisplay,extra) => NF(locale,{style:"unit",unit,unitDisplay,...extra});
equal(unitFormat("en","foot","long",{maximumFractionDigits:0}).format(-1.2),"-1 foot");
equal(unitFormat("en","foot","long",{minimumFractionDigits:1}).format(1),"1.0 feet");
equal(unitFormat("fr","meter","long").format(0),"0\u00a0mètre");
equal(unitFormat("fr-CA","meter","long").format(2),"2 mètres");
equal(unitFormat("en","kilometer-per-hour","narrow").format(60),"60km/h");
equal(unitFormat("en","byte-per-second","long").format(2),"2 bytes per second");
equal(unitFormat("en","percent","short").format(0.5),"0.5%");
equal((2n).toLocaleString("en",{style:"unit",unit:"nanosecond",unitDisplay:"long"}),"2 nanoseconds");
equal(unitFormat("en","microsecond","long").formatToParts(1).map(p=>p.type).join(","),"integer,literal,unit");
throws(TypeError,()=>NF("en",{style:"unit"}));
for (const unit of ["","Meter","meter-per-","meter-per-day-per-hour","meter\0","__proto__"])
    throws(RangeError,()=>NF("en",{unit}));

// Ranges retain the endpoint precision and distinguish endpoint and shared parts.
const hours = unitFormat("en","hour","long");
equal(hours.formatRange(2,1),"2–1 hours");
equal(hours.formatRange(-2,1),"-2 – 1 hours");
equal(hours.formatRangeToParts(1,2).map(p=>p.source).join(","),
    "startRange,shared,endRange,shared,shared");
equal(unitFormat("fr","hour","long").formatRange(0,1),"0–1\u00a0heure");
equal(NF("fr-CA",{maximumFractionDigits:0}).formatRange(3.1,3.2),"≈3");
equal(NF("fr",{maximumFractionDigits:0}).formatRangeToParts(3.1,3.2)[0].type,"approximatelySign");
equal(NF("en",{useGrouping:false}).formatRange("9007199254740992",9007199254740993n),
    "9007199254740992–9007199254740993");
equal(NF("en").formatRange(-0,0),"-0 – 0");
equal(NF("en",{signDisplay:"never"}).formatRange(-0,0),"~0");
throws(TypeError,()=>hours.formatRange(1));
throws(RangeError,()=>hours.formatRangeToParts(1,NaN));
const coercions = [];
throws(RangeError,()=>hours.formatRange({valueOf(){coercions.push(1);return NaN;}},
    {valueOf(){coercions.push(2);return 1;}}));
equal(coercions.join(","),"1,2");

// Accounting follows the displayed sign after rounding.
const accounting = money("en","USD",{currencySign:"accounting"});
equal(accounting.resolvedOptions().currencySign,"accounting");
equal(accounting.format(-123.45),"($123.45)");
equal(accounting.format(-0),"($0.00)");
equal(accounting.format(-Infinity),"($∞)");
equal(accounting.formatRange(-3,-2),"($3.00–2.00)");
equal(accounting.formatRange(-3.001,-3),"($3.00)");
equal(accounting.formatRangeToParts(1,-2).find(p=>p.source==="shared").value," – (");
equal(accounting.formatToParts(-1).map(p=>p.type).join(","),"literal,currency,integer,decimal,fraction,literal");
equal(money("fr-CA","CAD",{currencySign:"accounting"}).format(-1),"(1,00\u00a0$)");
equal(money("en","USD",{currencySign:"accounting",signDisplay:"negative"}).format(-0.001),"$0.00");
equal(money("en","USD",{currencySign:"accounting",notation:"compact"}).format(-1000),"-$1K");
equal((-2n).toLocaleString("en",{style:"currency",currency:"USD",currencySign:"accounting"}),"($2.00)");

// Currency names select a plural form from the rounded, visible digits.
const usdNames = money("en","USD",{currencyDisplay:"name",maximumFractionDigits:0});
equal(usdNames.format(1.2),"1 US dollar");
equal(usdNames.format(1.8),"2 US dollars");
equal(usdNames.formatRange(1,2),"1–2 US dollars");
equal(usdNames.formatRangeToParts(1,2).pop().source,"shared");
equal(money("en","USD",{currencyDisplay:"name"}).format(1),"1.00 US dollars");
equal(money("fr","USD",{currencyDisplay:"name"}).format(1),"1,00 dollar des États-Unis");
equal(money("en","ZZZ",{currencyDisplay:"name",maximumFractionDigits:0}).format(2),"2 ZZZ");
equal(money("fr-CA","XXX",{currencyDisplay:"name",maximumFractionDigits:0}).format(2),"2 (devise inconnue)");
equal((-1n).toLocaleString("en",{style:"currency",currency:"USD",currencyDisplay:"name",
    currencySign:"accounting",maximumFractionDigits:0}),"-1 US dollar");

// Numeric grouping profiles use Latin digits. Date locale selection is independent.
for (const [locale,small,large,firstGroup] of [
    ["en-IN","1,234","1,23,45,678.9","1"], ["hi-IN","1,234","1,23,45,678.9","1"],
    ["bn-BD","1,234","1,23,45,678.9","1"], ["de-DE","1.234","12.345.678,9","12"],
    ["tr-TR","1.234","12.345.678,9","12"], ["vi-VN","1.234","12.345.678,9","12"],
    ["es-ES","1234","12.345.678,9","12"], ["pt-PT","1234","12\u00a0345\u00a0678,9","12"]
]) {
    const f = NF(locale,{numberingSystem:"latn"});
    equal(f.resolvedOptions().locale,locale);
    equal(f.format(1234),small);
    equal(f.formatToParts(12345678.9)[0].value,firstGroup);
    equal(f.format(12345678.9),large);
    equal(NF(locale,{numberingSystem:"latn",useGrouping:"min2"}).format(1234),"1234");
    equal(NF(locale,{numberingSystem:"latn",useGrouping:"always"}).formatToParts(1234)[1].type,"group");
    equal(NF(locale,{numberingSystem:"latn",useGrouping:false}).format(12345678n),"12345678");
}
equal(NF(["de-DE","fr-CA"]).format(1234.5),"1.234,5");
equal(Intl.DateTimeFormat(["de-DE","fr-CA"]).resolvedOptions().locale,"fr-CA");

// Both forms of numbering-system selection apply to individual values and ranges.
equal(NF("bn-BD").format(1234567),"১২,৩৪,৫৬৭");
equal(NF("bn-BD-u-nu-latn").formatRange(1,2),"1–2");
equal(NF("en-u-nu-arab",{numberingSystem:"beng"}).resolvedOptions().locale,"en");
equal(NF("en-u-nu-arab",{numberingSystem:"invalid"}).resolvedOptions().locale,"en-u-nu-arab");
equal(NF("fr-u-nu-thai",{numberingSystem:"thai"}).formatRange(1,2),"๑–๒");
equal(NF("en",{numberingSystem:"arab",notation:"scientific"}).format(-0.0012),"\u061c-١٫٢اس\u061c-٣");
equal(NF("en-u-nu-arab",{style:"percent"}).formatToParts(0.5).map(p=>p.type).join(","),"integer,percentSign,literal");
equal((1234567890123456789n).toLocaleString("en",{numberingSystem:"deva",useGrouping:false}),"१२३४५६७८९०१२३४५६७८९");
throws(RangeError,()=>NF("en",{numberingSystem:"ar!"}));

// Locale compact divisors and labels are selected again after a rounding carry.
const indianShort = NF("en-IN",{notation:"compact"});
equal(indianShort.format(99999.5),"1L");
equal(indianShort.format(1e7),"1Cr");
equal(indianShort.format(1e10),"1KCr");
equal((1000000000000n).toLocaleString("en-IN",{notation:"compact"}),"1LCr");
equal(NF("en-IN",{notation:"compact",compactDisplay:"long"}).format(100000),"100 thousand");
const germanShort = NF("de-DE",{notation:"compact"});
equal(germanShort.format(99999),"99.999");
equal(germanShort.format(999999.5),"1\u00a0Mio.");
equal(germanShort.formatToParts(1e6).map(p=>p.type).join(","),"integer,literal,compact");
const germanLong = NF("de-DE",{notation:"compact",compactDisplay:"long"});
equal(germanLong.format(1e6),"1 Million");
equal(germanLong.format(1.1e6),"1,1 Millionen");
equal(indianShort.formatRange(1e7,2e7),"1–2Cr");

// The East Asian profiles advance at four-digit powers. Korean also has 천.
for (const [locale,myriad,hundredMillion,trillion] of [
    ["ja-JP","万","億","兆"], ["ko-KR","만","억","조"], ["zh-TW","萬","億","兆"]
]) {
    for (const compactDisplay of ["short","long"]) {
        const f = NF(locale,{notation:"compact",compactDisplay});
        equal(f.format(9999.5),"1"+myriad);
        equal(f.format(99999999.5),"1"+hundredMillion);
        equal(f.format(1000000000000n),"1"+trillion);
        equal(f.formatToParts(-100000000)[2].type,"compact");
        equal(f.formatToParts(-100000000)[2].value,hundredMillion);
    }
}
equal(NF("ko-KR",{notation:"compact"}).format(1000),"1천");
equal(NF("ja-JP",{notation:"compact"}).format(1000),"1000");
equal(NF("ja-JP",{notation:"compact"}).format(10000000000000000n),"1京");
equal(NF("zh-Hant-TW",{notation:"compact"}).format(10000),"1萬");
equal(NF.supportedLocalesOf(["zh-Hans"]).length,0);

// Regional currency symbols, minor units, name spacing and accounting signs.
for (const [locale,currency,expected] of [
    ["de-DE","EUR","-1.234,50 €"], ["de-DE","CHF","-1.234,50 CHF"],
    ["ja-JP","JPY","(￥1,235)"], ["ja-JP","CNY","(元 1,234.50)"],
    ["ko-KR","KRW","(₩1,235)"], ["zh-TW","TWD","($1,234.50)"],
    ["pt-PT","BRL","(1234,50 R$)"]
]) {
    const f = money(locale,currency,{currencySign:"accounting"});
    equal(f.format(-1234.5),expected);
    equal(f.formatToParts(-1234.5).map(p => p.value).join(""),expected);
}
equal(money("ja-JP","JPY",{currencyDisplay:"name"}).format(1),"1円");
equal(money("zh-TW","TWD",{currencyDisplay:"name"}).format(1),"1.00 新台幣");
equal(money("pt-PT","BRL",{currencyDisplay:"name"}).format(2),"2,00 reais brasileiros");
equal(money("pt-PT","EUR",{maximumFractionDigits:0}).formatRange(3,5),"3 - 5 €");

// Regional units can put words on both sides of the signed quantity.
for (const [locale,unit,expected] of [
    ["de-DE","kilometer-per-hour","-2 Kilometer pro Stunde"],
    ["ja-JP","kilometer-per-hour","時速 -2 キロメートル"],
    ["ko-KR","celsius","섭씨 -2도"],
    ["zh-TW","kilometer-per-hour","每小時 -2 公里"]
]) {
    const f = unitFormat(locale,unit,"long");
    equal(f.format(-2),expected);
    equal(f.formatToParts(-2).map(p=>p.value).join(""),expected);
}
const japaneseSpeed = unitFormat("ja-JP","kilometer-per-hour","long");
equal(japaneseSpeed.formatRange(-2,3),"時速 -2 ～ 3 キロメートル");
equal(japaneseSpeed.formatRange(2,2),"時速 約2 キロメートル");
equal(japaneseSpeed.formatRangeToParts(2,3)[0].source,"shared");
equal(unitFormat("de-DE","percent","short").format(2),"2\u00a0%");

// Supplementary-plane and nonconsecutive digits must remain whole in all parts.
equal(NF("en-u-nu-adlm").format(120.4),"𞥑𞥒𞥐.𞥔");
equal(NF("en",{numberingSystem:"hanidec"}).format(102),"一〇二");
equal(NF("en",{numberingSystem:"mathbold",notation:"scientific"}).formatToParts(1200).at(-1).value,"𝟑");
equal((9876543210n).toLocaleString("en-u-nu-fullwide",{useGrouping:false}),"９８７６５４３２１０");

if (typeof Temporal !== "undefined") {
    const format = new Intl.DurationFormat("en", {style:"digital", fractionalDigits:3});
    const fields = {days:-1, minutes:-2, seconds:-3, nanoseconds:-123456789};
    const expected = "-1 day, 0:02:03.123";
    equal(format.format(fields), expected);
    equal(Temporal.Duration.from(fields).toLocaleString("en", {style:"digital", fractionalDigits:3}), expected);
    const parts = format.formatToParts(fields);
    equal(parts.map(part => part.value).join(""), expected);
    equal(parts.filter(part => part.type === "minusSign").length, 1);
    equal(parts.find(part => part.type === "fraction").unit, "second");
    equal(new Intl.DurationFormat("fr", {style:"long"}).format({hours:1, minutes:2, seconds:3}),
          "1\u00a0heure, 2 minutes et 3\u00a0secondes");
}

if (typeof Intl.Locale === "function") {
    class BrandedLocale extends Intl.Locale {
        toString() { throw new Error("Formatter should read the locale slot"); }
    }
    const locale = new BrandedLocale("fr-CA");
    for (const input of [locale, [locale]]) {
        equal(new Intl.NumberFormat(input).resolvedOptions().locale, "fr-CA");
        equal(new Intl.DateTimeFormat(input).resolvedOptions().locale, "fr-CA");
    }
}
