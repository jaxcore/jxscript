#ifdef JX_INTL_TEMPORAL
#define JX_INTL_LUNISOLAR
#endif
// Private factory. CLDR group numbers correspond to date-format.inc.
(function (resolve, choice, field, supportedDates, selectNumberingSystem, digitSets, localizeDigits, wrapConstructor, unwrapFormatter) {
    "use strict";
#ifdef JX_INTL_MAC_ZONES
    const regionalZone = arguments[9];
#endif
#if defined(JX_INTL_LUNISOLAR) || defined(JX_INTL_ISLAMIC_CIVIL)
    const temporal = arguments[10];
    const calendars = temporal();
#endif
#ifdef JX_INTL_TEMPORAL
    const plainDate = 0, plainTime = 1, plainDateTime = 2, yearMonth = 3, monthDay = 4;
    const temporalInstant = 5, zonedDateTime = 6;
#endif
    const slots = new WeakMap();
    const DateClass = Date;
    const styles = ["full","long","medium","short"];
    const numeric = ["numeric","2-digit"];
    const names = ["narrow","short","long"];
    const widths = {narrow:5, short:3, long:4, numeric:1, "2-digit":2};
    const dateKeys = ["weekday","year","month","day"];
    const dateComponents = ["weekday","era","year","month","day"];
    const timeKeys = ["hour","minute","second"];
#ifdef JX_INTL_LUNISOLAR
    const pieces = /'([^']|'')*'|G+|y+|r+|U+|[ML]+|d+|E+|[hHKk]+|m+|s+|S+|a+|B+|z+|[^a-zA-Z']+|./g;
#else
    const pieces = /'([^']|'')*'|G+|y+|[ML]+|d+|E+|[hHKk]+|m+|s+|S+|a+|B+|z+|[^a-zA-Z']+|./g;
#endif
    const defaultFields = (o, keys) => { for (const k of keys) o[k] = "numeric"; };

#ifdef JX_INTL_LUNISOLAR
#ifdef JX_INTL_TEMPORAL
#include "lunisolar-format-data.js"
#else
#include "lunisolar-format-packed.js"
    let lunisolarData;
#endif
    function lunisolarDatePattern(o, data, patterns, french, external) {
        const {year,month,day,weekday} = o;
        const m = month === "long" ? "MMMM" : names.includes(month) ? "MMM" : month ? "M" : "";
        const y = year ? "yyyy" : "";
        const tail = day ? "d" : "";
        const skeletons = data.patterns;
        const key = y + m;
        const w = weekday ? "E" : "";
        const pattern = (weekday === "long" && skeletons[key + "EEEE" + tail]) ||
            skeletons[key + w + tail] ||
            (m === "MMMM" && skeletons[y + "MMM" + w + tail]);
        if (!pattern)
            return datePattern({...o,era:undefined},patterns,french,external)
                .replace(/'[^']*'|y+/g, token => token[0] === "'" ? token : "r");
        return pattern.replace(/'[^']*'|[ML]+|d+|E+/g, token => {
            const n = token.length;
            switch (token[0]) {
            case "M": case "L":
                return token[0].repeat(n >= 3 && month === "narrow" ? 5 :
                    n >= 3 && month === "long" ? 4 : n < 3 && month === "2-digit" ? 2 : n);
            case "E": return "E".repeat(widths[weekday]);
            case "d": return "d".repeat(Math.max(n,widths[day]));
            default: return token;
            }
        });
    }

    function lunisolarMonth(s, token, code) {
        const width = token.length;
        const month = code & 15;
        const leap = code & 16;
        const context = Number(token[0] === "L");
        const index = width === 5 ? 2 : width === 4 ? 1 : 0;
        const data = s.lunisolar;
        const label = width < 3 ? String(month).padStart(width,"0") : data.months[context][index][month-1];
        const localized = localizeDigits(label,s.digits);
        return leap ? (width < 3 ? data.leap[2] : data.leap[context][index]).replace("{0}",localized) : localized;
    }

    const lunarDayDigits = digitSets.hanidec;
    function formatLunisolarDay(s, day) {
        if (s.lunisolarNumbers === "hanidec")
            return localizeDigits(String(day),lunarDayDigits);
        if (day <= 10) return "初" + (day === 10 ? "十" : lunarDayDigits[day]);
        if (day === 20) return "二十";
        if (day === 30) return "三十";
        return (day < 20 ? "十" : "廿") + lunarDayDigits[day%10];
    }

#endif
#ifdef JX_INTL_TEMPORAL
    const indianMonthNames = {
        en: ["Chaitra","Vaisakha","Jyaistha","Asadha","Sravana","Bhadra","Asvina","Kartika","Agrahayana","Pausa","Magha","Phalguna"],
        fr: ["chaitra","vaishākh","jyaishtha","āshādha","shrāvana","bhādrapad","āshwin","kārtik","mārgashīrsha","paush","māgh","phālgun"],
        frShort: ["chai.","vai.","jyai.","āsha.","shrā.","bhā.","āshw.","kār.","mār.","pau.","māgh","phāl."],
        hi: ["चैत्र","वैशाख","ज्येष्ठ","आषाढ़","श्रावण","भाद्रपद","अश्विन","कार्तिक","अग्रहायण","पौष","माघ","फाल्गुन"],
    };
    const persianMonthNames = {
        en: ["Farvardin","Ordibehesht","Khordad","Tir","Mordad","Shahrivar","Mehr","Aban","Azar","Dey","Bahman","Esfand"],
        fr: ["farvardin","ordibehešt","khordâd","tir","mordâd","šahrivar","mehr","âbân","âzar","dey","bahman","esfand"],
        frShort: ["far.","ord.","kho.","tir","mor.","šah.","mehr","âbân","âzar","dey","bah.","esf."],
        fa: ["فروردین","اردیبهشت","خرداد","تیر","مرداد","شهریور","مهر","آبان","آذر","دی","بهمن","اسفند"],
        faNarrow: ["ف","ا","خ","ت","م","ش","م","آ","آ","د","ب","ا"],
    };
    const arabicIslamicMonths = [
        "محرم","صفر","ربيع الأول","ربيع الآخر","جمادى الأولى","جمادى الآخرة",
        "رجب","شعبان","رمضان","شوال","ذو القعدة","ذو الحجة",
    ];
    const japaneseEraNames = {
        __proto__: null,
        meiji: ["Meiji","明治","M"],
        taisho: ["Taishō","大正","T"],
        showa: ["Shōwa","昭和","S"],
        heisei: ["Heisei","平成","H"],
        reiwa: ["Reiwa","令和","R"],
    };
    function japaneseEraWidth(s) {
        return s.resolved.era || (s.resolved.dateStyle === "short" ? "narrow" : "short");
    }
#endif

    function zoneOption(zone) {
        const local = field();
        const id = zone === undefined ? local : `${zone}`;
        const lower = id.toLowerCase();
        for (const alias of ["UTC","GMT","Etc/GMT","Etc/UTC"]) {
            if (lower === alias.toLowerCase()) return {id:alias,offset:0,utc:true};
        }
        // IANA Etc/GMT names use the POSIX sign, opposite to a numeric offset.
        const etc = /^etc\/gmt([+-])(0|[1-9][0-9]?)$/.exec(lower);
        if (etc && +etc[2] <= (etc[1] === "+" ? 12 : 14))
            return {id:"Etc/GMT"+etc[1]+etc[2],offset:(etc[1] === "+" ? -60 : 60)*etc[2]};
        if (lower === "etc/gmt0") return {id:"Etc/GMT0",offset:0};
        const fixed = /^([+-])(\d\d)(?::?(\d\d))?$/.exec(id);
        if (fixed && +fixed[2]<24 && +(fixed[3] || 0)<60) {
            const offset = (fixed[1] === "-" ? -1 : 1) * (+fixed[2]*60 + +(fixed[3] || 0));
            return {id:(offset < 0 ? "-" : "+")+fixed[2]+":"+(fixed[3] || "00"),offset};
        }
#ifdef JX_INTL_MAC_ZONES
        const region = /^[A-Za-z0-9_+/-]+$/.test(id) && regionalZone(lower);
        if (region) return region;
#endif
        if (lower === local.toLowerCase()) return {id:local};
        throw new RangeError("Unsupported time zone: " + id);
    }

    function eraPattern(o, patterns, m, key, french) {
        const {year,day,weekday} = o;
        if (!year) {
            const fields = patterns[key] || [m, weekday && "E"].filter(Boolean).join(" ");
            if (!fields) return "G";
            return french ? "G " + fields : fields + " G";
        }
        if (!m && day) {
            if (weekday) return french ? patterns.Gy + " " + patterns.Ed : patterns.Ed + " " + patterns.Gy;
            return patterns.Gy + (french ? " ('jour': d)" : " ('day': d)");
        }
        const exact = patterns["G" + key];
        if (exact) return exact;
        if (m === "M" && day)
            return patterns.GyMMMEd.replace(patterns.GyMMMd, patterns.GyMd);
        if (m === "M") {
            const yearMonth = patterns.GyMd.replace(/d+[/-]|[/-]d+/,"");
            return yearMonth + (weekday ? " E" : "");
        }
        return (m ? patterns.GyMMM : patterns.Gy) + (weekday ? " E" : "");
    }

    function datePattern(o, patterns, french, external) {
        const {year,month,day,weekday} = o;
        const m = month && (widths[month] <= 2 ? "M" : "MMM");
        let key = (year ? "y" : "") + (m || "") + (weekday ? "E" : "") + (day ? "d" : "");
        let pattern = patterns[key];
        if (key === "E") pattern = "E";
        if (!pattern && year && day && weekday && !month)
            pattern = french ? "y "+patterns.Ed : patterns.Ed+" y";
        if (!pattern && year && day && !month)
            pattern = "y (" + (french ? "'jour'" : "'day'") + ": d)";
        if (!pattern) pattern = patterns[key.replace("E","")] || "";
        if (weekday && !pattern.includes("E"))
            pattern += " E";
        if (o.era) pattern = eraPattern(o,patterns,m,key,french);
        return pattern.replace(/'[^']*'|y+|[ML]+|d+|E+/g, token => {
            switch (token[0]) {
            case "'": return token;
            case "y": return year === "2-digit" ? "yy" : "y";
            case "L": case "M":
                if (external && widths[month] >= 3 && token.length < 3) return token;
                return "M".repeat(widths[month] >= 3 ? widths[month] : Math.max(token.length,widths[month]));
            case "E": return "E".repeat(widths[weekday]);
            case "d": return "d".repeat(Math.max(token.length,widths[day]));
            }
        });
    }

    const isoStyles = ["y MMMM d, EEEE","y MMMM d","y MMM d","y-MM-dd"];
    function isoDatePattern(o,french) {
        const {year,month,day,weekday} = o;
        const named = widths[month] >= 3;
        const y = year === "2-digit" ? "yy" : "y";
        const m = named ? "M".repeat(widths[month]) : year || day || month === "2-digit" ? "MM" : "M";
        const d = day === "2-digit" || (month && !named) ? "dd" : "d";
        let pattern = [year && y, month && m, day && d].filter(Boolean).join(named || !month ? " " : "-");
        if (year && day && !month && !weekday)
            pattern = y + (french ? " ('jour': " : " ('day': ") + d + ")";
        if (weekday) pattern += (day ? ", " : pattern ? " " : "") + "E".repeat(widths[weekday]);
        return o.era ? ("G " + pattern).trim() : pattern;
    }

    function timePattern(o, patterns, cycle, french, numberingSystem, localeDecimal) {
        const hour = cycle === "h11" || cycle === "h12" ? "h" : "H";
        const fraction = "S".repeat(o.fractionalSecondDigits || 0);
        const seconds = o.second || (fraction && o.minute);
        const flexible = o.dayPeriod && (!o.hour || hour === "h");
        let key = (o.hour ? hour : "") + (o.minute ? "m" : "") + (seconds ? "s" : "");
        if (!key) return flexible ? (fraction ? fraction + " B" : "B") : fraction;
        if (flexible && patterns["B"+key]) key = "B"+key;
        let pattern = patterns[key] || key;
        if (key === "hs") pattern = patterns.h + (french ? " ('seconde': s)" : " ('second': s)");
        if (key === "Hs") pattern = "s (" + (french ? "'heure'" : "'hour'") + ": " + patterns.H + ")";
        if (key === "s" || key === "m") pattern = key;
        if (o.hour === "2-digit") pattern = pattern.replace(/[hH]+/,hour.repeat(2));
        if (flexible && !pattern.includes("B")) {
            pattern = pattern.includes("a") ? pattern.replace("a","B") : pattern + " B";
        }
        if (fraction) {
            const decimal = localeDecimal ?? (numberingSystem === "arab" || numberingSystem === "arabext" ? "٫" : french ? "," : ".");
            if (seconds) pattern = pattern.replace(/'[^']*'|s+/g, token =>
                token[0] === "s" ? token + decimal + fraction : token);
            else pattern += " " + fraction;
        }
        return pattern;
    }

    function setup(locales, options, method) {
        const [base,unicode,nu,match = base] = resolve(locales);
        if (options === null) throw new TypeError("Invalid options");
        const opts = options === undefined ? {__proto__: null} : Object(options);
        choice(opts,"localeMatcher","best fit",["lookup","best fit"]);
        let numberingOption, calendarOption;
        for (const key of ["calendar","numberingSystem"]) {
            const value = opts[key];
            if (value === undefined) continue;
            const id = `${value}`;
            if (key === "numberingSystem") numberingOption = id;
            else calendarOption = id.toLowerCase();
            if (!/^[a-z0-9]{3,8}(?:-[a-z0-9]{3,8})*$/i.test(id))
                throw new RangeError("Invalid " + key);
        }
#if defined(JX_INTL_LUNISOLAR) || defined(JX_INTL_ISLAMIC_CIVIL)
        const extensionCalendar = /(?:^|-)ca-([a-z0-9]{3,8}(?:-[a-z0-9]{3,8})*)/.exec(unicode)?.[1];
        const ca = calendars.includes(extensionCalendar) ? extensionCalendar : undefined;
        const aliases = {islamicc:"islamic-civil", "ethiopic-amete-alem":"ethioaa"};
        calendarOption = aliases[calendarOption] || calendarOption;
        const calendar = calendars.includes(calendarOption) ? calendarOption : ca || "gregory";
#else
        const ca = /(?:^|-)ca-(gregory|iso8601)(?=$|-[a-z0-9]{2}(?:-|$))/.exec(unicode)?.[1];
        const calendar = calendarOption === "gregory" || calendarOption === "iso8601" ? calendarOption : ca || "gregory";
#endif
        const iso = calendar === "iso8601";
        const localeCycle = field(base,12,0);
        const numberingSystem = selectNumberingSystem(numberingOption,nu,localeCycle ? field(base,13,0) : "latn");
        const french = base.startsWith("fr");
        const hour12 = opts.hour12;
        const requestedCycle = choice(opts,"hourCycle",undefined,["h11","h12","h23","h24"]);
        const zoneInput = opts.timeZone;
        const zone = zoneOption(zoneInput);
        const extension = /(?:^|-)hc-(h11|h12|h23|h24)(?=$|-[a-z0-9]{2}(?:-|$))/.exec(unicode)?.[1];
        const defaultCycle = localeCycle ?? (french ? "h23" : "h12");
        let cycle = requestedCycle || extension || defaultCycle;
        if (hour12 !== undefined) cycle = hour12 ? ((base === "ja" || base.startsWith("ja-")) ? "h11" : "h12") : "h23";
        const o = {__proto__: null};
        for (const key of [...dateComponents,"dayPeriod",...timeKeys])
            o[key] = choice(opts,key,undefined,key === "month" ? [...numeric,...names] : (key === "weekday" || key === "era" || key === "dayPeriod") ? names : numeric);
        const fractional = opts.fractionalSecondDigits;
        if (fractional !== undefined) {
            const n = +fractional;
            if (!(n >= 1 && n <= 3)) throw new RangeError("Invalid fractionalSecondDigits");
            o.fractionalSecondDigits = Math.floor(n);
        }
        o.timeZoneName = choice(opts,"timeZoneName",undefined,["short","long","shortOffset","longOffset","shortGeneric","longGeneric"]);
        choice(opts,"formatMatcher","best fit",["basic","best fit"]);
        const ds = choice(opts,"dateStyle",undefined,styles), ts = choice(opts,"timeStyle",undefined,styles);
        const styled = !!(ds || ts);
        if (styled && Object.values(o).some(v => v !== undefined))
            throw new TypeError("Date/time styles cannot be combined with individual fields");
        if ((method === 1 && ts) || (method === 2 && ds)) throw new TypeError("Invalid style for Date method");
#ifdef JX_INTL_TEMPORAL
        const requestedFields = {...o};
        const explicitZone = zoneInput !== undefined;
#endif
        const needDate = method !== 2, needTime = method !== 1;
        if (!styled && !(needDate && dateKeys.some(k=>o[k])) && !(needTime && (o.dayPeriod || o.fractionalSecondDigits || timeKeys.some(k=>o[k])))) {
            if (method !== 2) defaultFields(o,["year","month","day"]);
            if (method === 2 || method === 3) defaultFields(o,timeKeys);
        }
        // The resolver returns false when it falls back to the default locale.
        if ((ts || o.hour) && unicode === false && hour12 === undefined && requestedCycle === undefined)
            cycle = field("hourCycle") || defaultCycle;
#ifdef JX_INTL_LUNISOLAR
#ifdef JX_INTL_TEMPORAL
        const localLunisolar = Object.hasOwn(lunisolarData,calendar) ? lunisolarData[calendar] : undefined;
#else
        const localLunisolar = calendar === "chinese" || calendar === "dangi"
            ? (lunisolarData ??= loadLunisolarData())[calendar] : undefined;
#endif
        const lunisolar = localLunisolar?.[base] || localLunisolar?.[base.split("-")[0]] || localLunisolar?.und;
        if (lunisolar) o.era = undefined;
#endif
#ifdef JX_INTL_TEMPORAL
        const japanese = calendar === "japanese";
        const indian = calendar === "indian", persian = calendar === "persian";
        const showPersianEra = persian && !base.startsWith("fa");
        const umalqura = calendar === "islamic-umalqura";
        if ((japanese || indian || showPersianEra || umalqura) && o.year && !o.era) o.era = "short";
#endif
        const twelveHour = cycle === "h11" || cycle === "h12";
        const overrideCycle = ts && twelveHour !== (defaultCycle === "h11" || defaultCycle === "h12");
        const clockBase = iso ? "en" : base;
        const patterns = !styled || (!iso && overrideCycle) ? JSON.parse(field(clockBase,0,0)) : {};

        let d = iso ? (ds ? isoStyles[styles.indexOf(ds)] : isoDatePattern(o,french)) :
            ds ? field(base,1,styles.indexOf(ds)) : datePattern(o,patterns,french,localeCycle);
#ifdef JX_INTL_LUNISOLAR
        const lunisolarNumbers = ds && lunisolar?.numbers[styles.indexOf(ds)];
        if (lunisolar) {
            d = ds ? lunisolar.styles[styles.indexOf(ds)] : lunisolarDatePattern(o,lunisolar,patterns,french,localeCycle);
        }
#endif
#ifdef JX_INTL_TEMPORAL
        else if (japanese && ds) {
            d = base.startsWith("ja") ? ds === "short" ? "Gy/M/d" : d.replace(/y+/, "Gy") :
                d.replace(/y+/, "y G");
        } else if ((indian || showPersianEra || umalqura) && ds) {
            d = d.replace(/y+/, "y G");
        }
#endif
#ifdef JX_INTL_HEBREW
        if (calendar === "hebrew" && d) {
            if (ds) {
                d = !french ? (ds === "full" ? "EEEE, d MMMM y" : ds === "long" ? "d MMMM y" : "d MMM y") :
                    ds === "full" ? "EEEE d MMMM y G" : ds === "long" ? "d MMMM y G" : ds === "medium" ? "d MMM y G" :
                    base === "fr-CA" ? "yy-MM-dd G" : "dd/MM/y G";
            } else if (o.month && o.month !== "narrow") {
                const textual = names.includes(o.month) || (!french && (o.day || o.year));
                if (textual) {
                    const year = o.year === "2-digit" ? "yy" : "y";
                    const weekday = d.match(/E+/)?.[0];
                    const day = d.match(/d+/)?.[0];
                    const month = o.month === "long" ? "MMMM" : "MMM";
                    const era = d.match(/G+/)?.[0];
                    d = [weekday && weekday + (french ? "" : ","), day, month,
                        o.year && year, era].filter(Boolean).join(" ");
                    if (!names.includes(o.month)) o.month = "short";
                }
            }
        }
#endif
        const localeDecimal = localeCycle && (numberingSystem === "arab" || numberingSystem === "arabext" ? "٫" : field(base,14,0));
        let t = ts ? field(base,2,styles.indexOf(ts)) : timePattern(o,patterns,cycle,french,numberingSystem,localeDecimal || undefined);
        if (iso && ts) {
            t = (twelveHour ? "hh:mm" : "HH:mm") + (ts === "short" ? "" : ":ss") +
                (twelveHour ? " a" : "") + (ts === "full" ? " zzzz" : ts === "long" ? " z" : "");
        } else if (overrideCycle) {
            const z = t.match(/ z+$/);
            t = timePattern({hour:"numeric",minute:"numeric",second:ts === "short" ? undefined : "numeric"},patterns,cycle,french) + (z ? z[0] : "");
        }
        if (o.timeZoneName) t += (t ? " " : "") + (o.timeZoneName.startsWith("long") ? "zzzz" : "z");
        const join = ds || (o.month === "long" ? "long" : o.month === "short" ? "medium" : "short");
#ifdef JX_INTL_LUNISOLAR
        const dateTimeJoin = d && t ? (d.match(/^E+$/) ? "{1} {0}" : field(base,3,styles.indexOf(join))) : undefined;
        const pattern = dateTimeJoin ? dateTimeJoin.replace("{1}",d).replace("{0}",t) : d || t.trim();
#else
        const pattern = d && t ? (d.match(/^E+$/) ? "{1} {0}" : field(base,3,styles.indexOf(join))).replace("{1}",d).replace("{0}",t) : d || t.trim();
#endif
        const tokens = pattern.match(pieces) || [];
        let suffix = ca === calendar ? "-ca-" + calendar : "";
        if (hour12 === undefined && extension === cycle) suffix += "-hc-" + cycle;
        if (nu === numberingSystem) suffix += "-nu-" + nu;
        const locale = suffix ? match + "-u" + suffix : match;
        const resolved = {__proto__: null, locale,calendar,numberingSystem,timeZone:zone.id};
        if (ts || o.hour) Object.assign(resolved,{hourCycle:cycle,hour12:twelveHour});
        if (ds) resolved.dateStyle = ds;
        if (ts) resolved.timeStyle = ts;
        if (!styled) {
            for (const k of [...dateComponents,"dayPeriod",...timeKeys,"fractionalSecondDigits","timeZoneName"])
                if (o[k] && (k !== "dayPeriod" || tokens.includes("B"))) resolved[k] = o[k];
            for (const [k,re] of [["month",/^MM$/],["day",/^dd$/],["hour",/^[hH]{2}$/],["minute",/^mm$/],["second",/^ss$/]])
                if (resolved[k] && tokens.some(t => re.test(t))) resolved[k] = "2-digit";
#ifdef JX_INTL_LUNISOLAR
            if (lunisolar) {
                const monthWidth = tokens.find(token => /^[ML]+$/.test(token))?.length;
                if (monthWidth)
                    resolved.month = ["numeric","2-digit","short","long","narrow"][monthWidth-1];
                if (o.year && tokens.some(token => /^[rU]/.test(token))) resolved.year = "numeric";
            }
#endif
            if (t === "m") resolved.minute = "numeric";
            if (t === "s") resolved.second = "numeric";
        }
        const periodRules = localeCycle && tokens.some(t => t[0] === "B") && JSON.parse(field(base,12,5));
        const periodHours = !periodRules && resolved.dayPeriod && field(base,7,0);
        const digits = numberingSystem === "latn" ? null : digitSets[numberingSystem];
        const zonePatterns = localeCycle && [field(base,12,1),field(base,12,2),field(base,12,3)];
        return {base,digits,zone,tokens,cycle,resolved,french,periodHours,periodRules,zonePatterns,date:d,time:t
#ifdef JX_INTL_LUNISOLAR
                ,lunisolar,lunisolarNumbers,dateTimeJoin
#endif
#ifdef JX_INTL_TEMPORAL
                ,requestedFields,explicitZone
#endif
        };
    }

    function zoneName(s,offset,long) {
        const zonePatterns = s.zonePatterns;
        const prefix = s.french ? "UTC" : "GMT";
        const offsetStyle = s.resolved.timeZoneName?.endsWith("Offset");
        if (!offset && !offsetStyle) {
            if (s.zone.utc && !s.resolved.timeZoneName?.endsWith("Generic"))
                return long ? (zonePatterns?.[2] || (s.french ? "temps universel coordonné" : "Coordinated Universal Time")) : "UTC";
            if (!s.zone.utc && s.zone.offset === 0) {
                if (long) return s.french ? "heure moyenne de Greenwich" : "Greenwich Mean Time";
                if (!s.french) return "GMT";
            }
        }
        if (!offset && zonePatterns) return zonePatterns[1];
#ifdef JX_INTL_MAC_ZONES
        const absoluteSeconds = Math.round(Math.abs(offset)*60);
        const n = Math.floor(absoluteSeconds/60);
        const tail = absoluteSeconds%60;
#else
        const n = Math.abs(offset);
#endif
        const h = Math.floor(n/60), m = n%60;
        const absolute = (offset < 0 ? (s.french ? "−" : "-") : "+") +
            #ifdef JX_INTL_MAC_ZONES
            String(h).padStart(long ? 2 : 1,"0") + (m || tail || long ? ":"+String(m).padStart(2,"0") : "") +
            (tail ? ":"+String(tail).padStart(2,"0") : "");
#else
            String(h).padStart(long ? 2 : 1,"0") + (m || long ? ":"+String(m).padStart(2,"0") : "");
#endif
        return zonePatterns ? zonePatterns[0].replace("{0}",absolute) : prefix + absolute;
    }

    const partTypes = {__proto__:null,
#ifdef JX_INTL_LUNISOLAR
        r:"relatedYear",U:"yearName",
#endif
        G:"era",y:"year",M:"month",L:"month",d:"day",E:"weekday",
        h:"hour",H:"hour",k:"hour",K:"hour",m:"minute",s:"second",S:"fractionalSecond",B:"dayPeriod",a:"dayPeriod",z:"timeZoneName"};
    function endpoint(s, value) {
        const stamp = value === undefined ? DateClass.now() : +value;
#ifdef JX_INTL_TEMPORAL
        let initialYearAdjustment = 0;
        let dateValue = stamp;
        if (s.temporalPlain && Math.abs(stamp) > 8640000000000000) {
            initialYearAdjustment = Math.sign(stamp) * 400;
            dateValue -= Math.sign(stamp) * 146097 * 86400000;
        }
        const date = new DateClass(dateValue);
#else
        const date = new DateClass(stamp);
#endif
        if (!Number.isFinite(date.getTime())) throw new RangeError("Invalid time value");
#ifdef JX_INTL_MAC_ZONES
        const local = s.zone.offset === undefined && !s.zone.secondsAt;
        const seconds = s.zone.secondsAt ? s.zone.secondsAt(date.getTime()) :
            60 * (local ? -date.getTimezoneOffset() : s.zone.offset);
        const offset = seconds / 60;
#else
        const local = s.zone.offset === undefined;
        const offset = local ? -date.getTimezoneOffset() : s.zone.offset;
#endif
        let yearAdjustment = 0;
#ifdef JX_INTL_TEMPORAL
        yearAdjustment = initialYearAdjustment;
#endif
        if (!local && offset) {
#ifdef JX_INTL_MAC_ZONES
            let shifted = date.getTime() + seconds*1000;
#else
            let shifted = date.getTime() + offset*60000;
#endif
            // At the TimeClip limits, move by a whole Gregorian cycle before
            // extracting fields. Weekdays and leap days repeat every 400 years.
            if (Math.abs(shifted) > 8640000000000000) {
                const direction = Math.sign(shifted);
                shifted -= direction * 146097 * 86400000;
                yearAdjustment += direction * 400;
            }
            date.setTime(shifted);
        }
        const get = key => date[(local ? "get" : "getUTC") + key]();
        const hour = get("Hours");
#if defined(JX_INTL_LUNISOLAR) || defined(JX_INTL_ISLAMIC_CIVIL)
        let calendarFields;
        const calendarId = s.resolved.calendar;
        if (calendarId !== "iso8601" && calendarId !== "gregory") {
            const day = Math.floor((local ? date.getTime() + offset*60000 : date.getTime()) / 86400000)
                + yearAdjustment / 400 * 146097;
            calendarFields = temporal(day, calendars.indexOf(calendarId));
        }
#endif
#ifdef JX_INTL_LUNISOLAR
        const yearNameIndex = s.lunisolar ? ((calendarFields[0]-4)%60+60)%60 : 0;
#endif
        function tokenValue(t) {
            const n = t.length;
            let v;
            switch(t[0]) {
            case "'": return t === "''" ? "'" : t.slice(1,-1).replace(/''/g,"'");
            case "G":
#ifdef JX_INTL_ISLAMIC_CIVIL
                if (calendarId === "islamic-civil") return calendarFields[4] === "bh" ? "BH" : "AH";
#endif
#ifdef JX_INTL_TEMPORAL
                if (calendarFields) {
                    const era = calendarFields[4];
                    if (calendarId === "japanese") {
                        const width = japaneseEraWidth(s);
                        const namesForEra = japaneseEraNames[era];
                        return namesForEra ? namesForEra[width === "narrow" ? 2 : s.base.startsWith("ja") ? 1 : 0] :
                            field(s.base,9,names.indexOf(width)*2 + (era === "ce"));
                    }
                    if (calendarId === "indian") {
                        if (s.base.startsWith("hi")) return "शक";
                        return s.french && s.resolved.era === "long" ? "ère Saka" : "Śaka";
                    }
                    if (calendarId === "persian")
                        return s.base.startsWith("fa") ? "هجری شمسی" : s.french ? "A. P." : "AP";
                    if (calendarId === "buddhist") return s.french ? "E. B." : "BE";
                    if (calendarId === "roc") return era === "broc" ? (s.french ? "av. RdC" : "B.R.O.C.") : (s.french ? "RdC" : "Minguo");
                    if (calendarId === "islamic-umalqura") {
                        if (s.base.startsWith("ar")) return era === "bh" ? "ق.هـ" : "هـ";
                        return era === "bh" ? "BH" : s.french && s.resolved.dateStyle === "short" ? "H" : "AH";
                    }
                    if (calendarId.startsWith("islamic-")) return era === "bh" ? "BH" : "AH";
                    if (calendarId === "ethioaa" || era === "aa") return "AA";
#ifdef JX_INTL_HEBREW
                    if (calendarId === "hebrew") return s.french ?
                        (n === 4 ? "Anno Mundi" : s.base === "fr-CA" ? "AM" : "A. M.") : "AM";
#endif
                    return s.french && calendarId === "coptic" ? "ap. D." : "AM";
                }
#endif
                return field(s.base,9,names.indexOf(s.resolved.era || "short")*2 + (get("FullYear")+yearAdjustment > 0));
#ifdef JX_INTL_LUNISOLAR
            case "r": return localizeDigits(String(calendarFields[0]),s.digits);
            case "U": return s.lunisolar.years[yearNameIndex];
#endif
            case "y":
#ifdef JX_INTL_LUNISOLAR
                if (s.lunisolar) {
                    v = yearNameIndex + 1;
                } else
#endif
#ifdef JX_INTL_TEMPORAL
                if (calendarFields) {
                    v = calendarFields[3] ?? calendarFields[0];
                    if (calendarId === "japanese" && v === 1 && s.base.startsWith("ja") &&
                        japaneseEraNames[calendarFields[4]] && japaneseEraWidth(s) !== "narrow")
                        return "元";
                } else
#endif
#ifdef JX_INTL_ISLAMIC_CIVIL
                if (calendarId === "islamic-civil") v = calendarFields[3];
                else
#endif
                { v = get("FullYear")+yearAdjustment; if (v<=0) v=1-v; }
                if(n===2) v%=100; break;
            case "L": case "M":
#ifdef JX_INTL_LUNISOLAR
                if (s.lunisolar)
                    return lunisolarMonth(s,t,calendarFields[5]);
#endif
#ifdef JX_INTL_TEMPORAL
                v = calendarFields ? calendarFields[1] - 1 : get("Month");
#ifdef JX_INTL_HEBREW
                if (n>=3 && calendarId === "hebrew")
                    return temporal(calendarId, v, s.french, n, calendarFields[0]);
#endif
                if (n>=3 && calendarId === "indian") {
                    if (n === 5) return localizeDigits(String(v + 1),s.digits);
                    const labels = s.base.startsWith("hi") ? indianMonthNames.hi :
                        s.french ? (n === 3 ? indianMonthNames.frShort : indianMonthNames.fr) : indianMonthNames.en;
                    return labels[v];
                }
                if (n>=3 && calendarId === "persian") {
                    if (s.base.startsWith("fa")) return (n === 5 ? persianMonthNames.faNarrow : persianMonthNames.fa)[v];
                    if (n === 5) return localizeDigits(String(v + 1),s.digits);
                    const labels = s.french ? (n === 3 ? persianMonthNames.frShort : persianMonthNames.fr) : persianMonthNames.en;
                    return labels[v];
                }
                if (n>=3 && calendarId === "islamic-umalqura" && s.base.startsWith("ar"))
                    return n === 5 ? localizeDigits(String(v + 1),s.digits) : arabicIslamicMonths[v];
                if (n>=3 && calendarFields && calendarId !== "buddhist" && calendarId !== "roc" && calendarId !== "japanese")
                    return temporal(calendarId, v, s.french, n);
#elif defined(JX_INTL_ISLAMIC_CIVIL)
                v = calendarFields ? calendarFields[1] - 1 : get("Month");
                if (calendarId === "islamic-civil" && n >= 3) return temporal(calendarId,v,s.french,n);
#else
                v = get("Month");
#endif
                if(n>=3) return field(s.base,4,(n===3 ? 12 : n===5 ? 24 : 0)+v);
                v++; break;
            case "d":
#if defined(JX_INTL_LUNISOLAR) || defined(JX_INTL_ISLAMIC_CIVIL)
                v = calendarFields ? calendarFields[2] : get("Date");
#ifdef JX_INTL_LUNISOLAR
                if (s.lunisolarNumbers)
                    return formatLunisolarDay(s,v);
#endif
#else
                v=get("Date");
#endif
                break;
            case "E": return field(s.base,5,(n<=3 ? 7 : n===5 ? 14 : 0)+get("Day"));
            case "h": case "H": case "K": case "k":
                v = s.cycle === "h12" ? hour%12 || 12 : s.cycle === "h11" ? hour%12 : s.cycle === "h24" ? hour || 24 : hour;
                break;
            case "m": v=get("Minutes"); break;
            case "s": v=get("Seconds"); break;
            case "S": return localizeDigits(String(get("Milliseconds")).padStart(3,"0").slice(0,n),s.digits);
            case "B": {
                if (s.periodRules) {
                    const minute = hour*60 + get("Minutes");
                    const rule = (s.resolved.dayPeriod && s.periodRules.exact.find(row => row[0] === minute && !get("Seconds"))) ||
                        s.periodRules.ranges.find(([from,before]) => from < before ?
                            minute >= from && minute < before : minute >= from || minute < before);
                    const labels = rule?.at(-1) || s.periodRules.ampm[hour < 12 ? 0 : 1];
                    return labels[Math.max(0,names.indexOf(s.resolved.dayPeriod || "short"))];
                }
                // Noon uses the precision displayed by the selected pattern.
                const noon = hour === 12 && !(s.resolved.minute && get("Minutes")) &&
                    !(s.resolved.second && get("Seconds"));
                const period = noon ? 4 : +s.periodHours[hour];
                return field(s.base,8,names.indexOf(s.resolved.dayPeriod)*5 + period);
            }
            case "a": return field(s.base,6,hour<12 ? 0 : 1);
            case "z":
#if defined(JX_INTL_MAC_ZONES) && defined(JX_INTL_TEMPORAL)
                if (s.zone.nameAt && !s.resolved.timeZoneName?.endsWith("Offset")) {
                    const generic = s.resolved.timeZoneName?.endsWith("Generic");
                    const label = s.zone.nameAt(stamp,s.base,n>=4,generic);
                    if (label) return localizeDigits(label,s.digits);
                }
#endif
                return localizeDigits(zoneName(s,offset,n>=4),s.digits);
            default: return t.replace(/\u202f/g," ");
            }
            return localizeDigits(String(v).padStart(n,"0"),s.digits);
        }
#if defined(JX_INTL_LUNISOLAR) || defined(JX_INTL_ISLAMIC_CIVIL)
        if (calendarFields)
            return {tokenValue, year:calendarFields[0], month:calendarFields[1]-1, day:calendarFields[2], era:calendarFields[4], hour};
#endif
        return {tokenValue, year:get("FullYear")+yearAdjustment, month:get("Month"), day:get("Date"), hour};
    }
#ifdef JX_INTL_TEMPORAL
    function prepare(s, record, localeMethod) {
        const [type, stamp, calendar, zone] = record;
        if (type === zonedDateTime && !localeMethod)
            throw new TypeError("Use ZonedDateTime.toLocaleString");
        if (type === zonedDateTime && s.explicitZone)
            throw new TypeError("ZonedDateTime supplies its own time zone");
        const source = s.requestedFields;
        const resolved = s.resolved;
        const isInstant = type === temporalInstant;
        const dateAllowed = type !== plainTime;
        const timeAllowed = isInstant || type === plainTime || type === plainDateTime || type === zonedDateTime;
        if (localeMethod && ((!dateAllowed && resolved.dateStyle) || (!timeAllowed && resolved.timeStyle)))
            throw new TypeError("No formatting style for Temporal type");
        const calendarMustMatch = type === yearMonth || type === monthDay || calendar !== "iso8601";
        if (calendar && calendarMustMatch && calendar !== resolved.calendar)
            throw new RangeError("Temporal and formatter calendars differ");
        if (isInstant && (resolved.dateStyle || resolved.timeStyle ||
            [...dateKeys,...timeKeys,"dayPeriod","fractionalSecondDigits"].some(key => source[key] !== undefined)))
            return [s, stamp];
        const options = {__proto__: null, calendar: resolved.calendar,
            numberingSystem: resolved.numberingSystem, hourCycle: s.cycle,
            timeZone: isInstant ? resolved.timeZone : type === zonedDateTime ? zone : "UTC"};
        const dateFields = type === yearMonth ? ["year","month","era"] : type === monthDay ? ["month","day"] : dateComponents;
        const timeFields = [...timeKeys,"dayPeriod","fractionalSecondDigits"];
        if (isInstant || type === zonedDateTime) timeFields.push("timeZoneName");
        const fields = [...(dateAllowed ? dateFields : []), ...(timeAllowed ? timeFields : [])];
        const hasStyle = resolved.dateStyle || resolved.timeStyle;
        if (hasStyle) {
            if (dateAllowed) options.dateStyle = resolved.dateStyle;
            if (timeAllowed) options.timeStyle = resolved.timeStyle;
            if (options.dateStyle && (type === yearMonth || type === monthDay)) {
                const width = ["full","long"].includes(options.dateStyle) ? "long" : options.dateStyle === "medium" ? "short" : "numeric";
                for (const key of dateFields)
                    if (key !== "era") options[key] = key === "month" ? width : "numeric";
                options.dateStyle = undefined;
            } else if (!options.dateStyle && !options.timeStyle) {
                throw new TypeError("No formatting style for Temporal type");
            }
        } else {
            for (const key of fields)
                options[key] = source[key];
            const substantive = key => key !== "era" && key !== "timeZoneName";
            if (!fields.some(key => substantive(key) && options[key] !== undefined)) {
                if (Object.keys(source).some(key => substantive(key) && source[key] !== undefined))
                    throw new TypeError("No formatting fields for Temporal type");
                if (dateAllowed) for (const key of dateFields)
                    if (key !== "era" && key !== "weekday") options[key] = "numeric";
                if (timeAllowed) defaultFields(options,timeKeys);
                if (type === zonedDateTime && options.timeZoneName === undefined)
                    options.timeZoneName = "short";
            }
        }
        const selected = setup(resolved.locale,options,0);
        if (!isInstant && type !== zonedDateTime) {
            selected.temporalPlain = true;
            selected.time = selected.time.replace(/\s*z+$/, "");
            selected.tokens = selected.tokens.filter((t,i,list) => t[0] !== "z" &&
                !(i+1 === list.length-1 && list[i+1][0] === "z" && /^\s+$/.test(t)));
        }
        return [selected,stamp];
    }
#endif
    function render(s, value, parts, localeMethod) {
#ifdef JX_INTL_TEMPORAL
        const record = temporal(value);
        if (record) [s,value] = prepare(s,record,localeMethod);
#endif
        const {tokenValue} = endpoint(s,value);
        let text = "";
        for (const token of s.tokens) {
            const value = tokenValue(token);
            if (parts) {
                const type = partTypes[token[0]] ?? "literal";
                const last = parts[parts.length-1];
                if (type === "literal" && last?.type === "literal") last.value += value;
                else parts.push({type,value});
            } else text += value;
        }
        return parts || text;
    }
    // Locale fields follow the generator's sorted CLDR interval skeletons.
    const intervalKeys = "Bh Bhm Gy GyM GyMEd GyMMM GyMMMEd GyMMMd GyMd H Hm Hmv Hv M MEd MMM MMMEd MMMd Md d h hm hmv hv y yM yMEd yMMM yMMMEd yMMMM yMMMd yMd".split(" ");
    function appendParts(out,tokens,point,source) {
        for (const token of tokens) {
            const type = partTypes[token[0]] || "literal";
            const value = token.includes("\u202f") && type === "literal" ? token : point.tokenValue(token);
            const prev = out[out.length-1];
            if (type === "literal" && prev?.type === type && prev.source === source) prev.value += value;
            else out.push({type,value,source});
        }
    }
    function intervalPattern(s,key,diff) {
        const index = intervalKeys.indexOf(key);
        if (index < 0) return;
        const base = s.resolved.calendar === "iso8601" ? "en" : s.base;
        const variants = JSON.parse(field(base,11,index));
        for (const differences of Object.keys(variants))
            if (differences.includes(diff)) return variants[differences];
    }
    function intervalParts(pattern,requested,start,end) {
        const [left,separator,right] = pattern.split(/(\s*[–～〜至]\s*|\s+'à'\s+)/);
        if (right === undefined) return;
        const sides = [left,right].map(side => (side.match(pieces) || []).map(t => {
            const orig = requested.find(v=>partTypes[v[0]] && partTypes[v[0]] === partTypes[t[0]]);
            if (orig && ("Ey".includes(t[0]) || ("ML".includes(t[0]) && orig.length >= 3))) return orig;
            return t;
        }));
        const out = [];
        for (let i=0; i<2; i++) {
            const side = sides[i], other = sides[1-i];
            const repeated = side.map(t=>!!partTypes[t[0]] && other.some(v=>partTypes[t[0]] === partTypes[v[0]]));
            const first = repeated.indexOf(true), last = repeated.lastIndexOf(true);
            for (let j=0; j<side.length; j++) {
                const source = j >= first && j <= last ? (i ? "endRange" : "startRange") : "shared";
                appendParts(out,[side[j]],i ? end : start,source);
            }
            if (!i) appendParts(out,separator.match(pieces),start,"shared");
        }
        return out;
    }
#ifdef JX_INTL_LUNISOLAR
    function lunisolarRange(s, a, b, start) {
        const difference = a.year !== b.year ? "y" : a.month !== b.month ? "M" : a.day !== b.day ? "d" : "";
        if (s.time && !difference) return;

        let date = s.date.match(pieces) || [];
        const first = symbols => date.find(token => symbols.includes(token[0]));
        const year = first("yrU"), month = first("ML"), weekday = first("E"), day = first("d");
        const addYear = difference === "y" && !year && month && day;
        if (!s.time && !addYear && !(year && difference === "y") &&
            date.every(token => a.tokenValue(token) === b.tokenValue(token)))
            return render(s,start,[]).map(part => ({...part,source:"shared"}));

        const data = s.lunisolar;
        if (!s.time && !addYear) {
            const key = (year ? "y" : "") + (month ? "M".repeat(month.length >= 3 ? 3 : 1) : "") +
                (weekday ? "E" : "") + (day ? "d" : "");
            const pattern = data.intervals[key]?.[difference];
            const interval = pattern && intervalParts(pattern,date,a,b);
            if (interval) {
                // A CLDR interval can choose a different year representation.
                // Use it only if each endpoint retains its selected fields.
                const matches = (point, source) => {
                    const expected = date.filter(token => partTypes[token[0]]);
                    const actual = interval.filter(part => part.type !== "literal" &&
                        (part.source === source || part.source === "shared"));
                    return expected.length === actual.length && expected.every(token =>
                        actual.some(part => part.type === partTypes[token[0]] && part.value === point.tokenValue(token)));
                };
                if (matches(a,"startRange") && matches(b,"endRange")) return interval;
            }
        }

        if (addYear) {
            const options = {__proto__:null,...s.resolved,year:"numeric"};
            const patterns = JSON.parse(field(s.base,0,0));
            date = lunisolarDatePattern(options,data,patterns,s.french,field(s.base,12,0)).match(pieces);
        }
        let tokens = date;
        if (s.time) {
            const datePattern = date.length ? date.join("") : data.patterns.yyyyMd;
            tokens = (s.dateTimeJoin || field(s.base,3,3)).replace("{1}",datePattern).replace("{0}",s.time).match(pieces);
        }

        const out = [];
        for (const token of data.rangeFallback.split(/(\{[01]\})/)) {
            if (token === "{0}") appendParts(out,tokens,a,"startRange");
            else if (token === "{1}") appendParts(out,tokens,b,"endRange");
            else if (token) out.push({type:"literal",value:token,source:"shared"});
        }
        return out;
    }
#endif
    function range(s,start,end) {
        if (start === undefined || end === undefined) throw new TypeError("Both range endpoints are required");
#ifdef JX_INTL_TEMPORAL
        const xRecord = temporal(start), yRecord = temporal(end);
        if (xRecord || yRecord) {
            if (!xRecord) start = +start;
            if (!yRecord) end = +end;
            if (!xRecord || !yRecord || xRecord[0] !== yRecord[0])
                throw new TypeError("Range endpoints must have the same Temporal type");
            if (xRecord[2] !== yRecord[2])
                throw new RangeError("Range endpoints must have the same calendar");
            [s,start] = prepare(s,xRecord,false);
            end = yRecord[1];
        }
#endif
        const x = +start, y = +end;
        const a = endpoint(s,x), b = endpoint(s,y);
#ifdef JX_INTL_LUNISOLAR
        if (s.lunisolar) {
            const parts = lunisolarRange(s,a,b,x);
            if (parts) return parts;
        }
#endif
        const date = s.date.match(pieces) || [], time = s.time.match(pieces) || [];
        const first = c => s.tokens.find(t=>t[0] === c);
        const month = first("M") || first("L");
        const hour = first("h") ? "h" : first("H") ? "H" : "";
        let key = (first("G") ? "G" : "") + (first("y") ? "y" : "") +
            (month ? (month.length >= 3 ? "MMM" : "M") : "") + (first("E") ? "E" : "") + (first("d") ? "d" : "");
        const eraChange =
#ifdef JX_INTL_TEMPORAL
            (["japanese","indian","persian","islamic-umalqura"].includes(s.resolved.calendar)) ? a.era !== b.era :
#endif
            (a.year > 0) !== (b.year > 0);
        const dateDiff = eraChange ? "G" : a.year !== b.year ? "y" : a.month !== b.month ? "M" : a.day !== b.day ? "d" : "";
        const visibleDateDiff = dateDiff && (time.length || dateDiff === "G" || key.includes(dateDiff) ||
            (dateDiff === "y" && month) || (dateDiff !== "d" && first("d")) || first("E"));
        const timeDiff = time.find(t => partTypes[t[0]] && a.tokenValue(t) !== b.tokenValue(t));
        const hiddenHourDiff = time.length && a.hour !== b.hour && !hour && !first("B");
        if (!visibleDateDiff && !timeDiff && !hiddenHourDiff)
            return render(s,x,[]).map(p=>({...p,source:"shared"}));

        const iso = s.resolved.calendar === "iso8601";
        let datePattern = s.date;
        const patterns = () => JSON.parse(field(s.base,0,0));
        if (visibleDateDiff && !date.length) datePattern = iso ? "y-MM-dd" : patterns().yMd;
        if (eraChange && !first("G") && (first("y") || !date.length)) {
            if (iso) datePattern = "G " + datePattern;
            else if (!date.length || (time.length && key === "yMd")) {
                datePattern = patterns().GyMd.replace(/y+|M+|d+/g,t => {
                    const original = first(t[0]);
                    return original && original.length > t.length ? original : t;
                });
            } else datePattern += " G";
            key = "G" + key;
        } else if (dateDiff === "y" && !first("y") && month && first("d")) {
            key = "y" + key;
            datePattern = iso ? "y" + (month.length >= 3 ? " " : "-") + datePattern : patterns()[key] || datePattern;
        }
        let pattern;
        if (visibleDateDiff && !time.length) {
            if (iso) {
                // Year-first ISO patterns can share the leading year or year/month.
                if (dateDiff === "y" && (key === "y" || key === "Gy")) pattern = "y–y";
                if (!eraChange && month?.length >= 3 && first("d") && first("y")) {
                    const rest = datePattern.slice(datePattern.indexOf(month));
                    if (dateDiff === "M" || (dateDiff === "d" && first("E")))
                        pattern = datePattern + " – " + rest;
                    else if (dateDiff === "d") pattern = datePattern + "–" + first("d");
                }
            } else {
#ifdef JX_INTL_HEBREW
                if (s.resolved.calendar !== "hebrew")
#endif
#ifdef JX_INTL_TEMPORAL
                if (s.resolved.calendar !== "japanese" || !eraChange)
#endif
                    pattern = intervalPattern(s,key,dateDiff);
            }
            const parts = pattern && intervalParts(pattern,date,a,b);
            if (parts) return parts;
        }
        if (!visibleDateDiff && time.length) {
            const flex = first("B"), am = first("a");
            const period = flex || am;
            const timeKey = (flex ? "B" : "") + hour + (first("m") ? "m" : "") +
                (first("s") ? "s" : "") + (first("S") ? "S" : "") + (first("z") ? "v" : "");
            const diff = period && a.tokenValue(period) !== b.tokenValue(period) ? period[0] :
                a.hour !== b.hour ? hour : timeDiff?.[0];
            pattern = intervalPattern(s,timeKey,diff);
#ifdef JX_INTL_MAC_ZONES
            const zoneToken = first("z");
            if (pattern && zoneToken && s.zone.secondsAt && a.tokenValue(zoneToken) !== b.tokenValue(zoneToken))
                pattern = undefined;
#endif
            // Generic zone patterns use v. Keep the formatter's requested zone style.
            if (pattern && first("z")) pattern = pattern.replace(/v+/g,first("z"));
        }
        const separator = iso ? " – " : field(s.base,10,0);
        const out = [];
        const join = s.french ? " " : ", ";
        const tokens = datePattern.match(pieces) || [];
        if (!visibleDateDiff && time.length) {
            if (date.length) appendParts(out,[...date,", "],a,"shared");
            const parts = pattern && intervalParts(pattern,time,a,b);
            if (parts) return out.concat(parts);
        }
        // Cross-date intervals use the unpadded 12-hour range pattern.
        const fields = visibleDateDiff && time.length ? [...tokens,join,...time.map(t=>t === "hh" ? "h" : t)] :
            time.length ? time : tokens;
        const lastField = fields.findLastIndex(t=>partTypes[t[0]]);
        const core = fields.slice(0,lastField+1), suffix = fields.slice(lastField+1);
        appendParts(out,core,a,"startRange");
        appendParts(out,suffix,a,"shared");
        appendParts(out,[separator],a,"shared");
        appendParts(out,core,b,"endRange");
        appendParts(out,suffix,b,"shared");
        return out;
    }
    function initialize(instance, locales, options) {
        slots.set(instance,setup(locales,options,0));
    }
    function state(receiver) {
        const s = slots.get(receiver);
        if (!s) throw new TypeError("Expected Intl.DateTimeFormat");
        return s;
    }
    const methods = {
        supportedLocalesOf(locales, options = undefined) { return supportedDates(locales,options,true); },
        get format() {
            const s=state(unwrapFormatter(this, DateTimeFormat, slots));
            return s.bound ??= value=>render(s,value);
        },
        formatToParts(value) { return render(state(this),value,[]); },
        formatRange(start,end) { return range(state(this),start,end).map(p=>p.value).join(""); },
        formatRangeToParts(start,end) { return range(state(this),start,end); },
        resolvedOptions() { return {...state(unwrapFormatter(this, DateTimeFormat, slots)).resolved}; }
    };
    const DateTimeFormat = wrapConstructor(function DateTimeFormat() {}, initialize, undefined, true, true);
    Object.defineProperties(DateTimeFormat,{
        prototype:{writable:false},
        supportedLocalesOf:{configurable:true,writable:true,value:methods.supportedLocalesOf}
    });
    Object.defineProperties(DateTimeFormat.prototype,{
        format:{configurable:true,get:Object.getOwnPropertyDescriptor(methods,"format").get},
        formatToParts:{configurable:true,writable:true,value:methods.formatToParts},
        formatRange:{configurable:true,writable:true,value:methods.formatRange},
        formatRangeToParts:{configurable:true,writable:true,value:methods.formatRangeToParts},
        resolvedOptions:{configurable:true,writable:true,value:methods.resolvedOptions},
        [Symbol.toStringTag]:{configurable:true,value:"Intl.DateTimeFormat"}
    });
    return {DateTimeFormat,formatDate(value,locales,options,method){
#ifdef JX_INTL_TEMPORAL
        if (method === 4) return render(setup(locales,options,0),value,undefined,true);
#endif
        return render(setup(locales,options,method),value);
    }};
})
