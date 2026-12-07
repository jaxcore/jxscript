// Loaded on first use of the realm's Collator or String.localeCompare.
(function (forEachLocale, choice, defaultLocale, wrapConstructor, collationElements) {
    "use strict";
    const collatorSlots = new WeakMap();
    function supportedBase(record) {
        const language = record.tag.split("-")[0];
        if (language === "de" || language === "th") return language;
        if (language === "en" || language === "fr") return record.base;
    }
    function initialize(instance, locales, options) {
        let match;
        forEachLocale(locales, record => { if (!match && supportedBase(record)) match = record; },true);
        let locale = match ? supportedBase(match) : defaultLocale();
        const german = locale === "de", thai = locale === "th";
        const unicode = match?.unicode ?? "";
        if (options === null) throw new TypeError("Invalid options");
        const opts = options === undefined ? {__proto__:null} : Object(options);
        const usage = choice(opts,"usage","sort",["sort","search"]);
        choice(opts,"localeMatcher","best fit",["lookup","best fit"]);
        const requested = opts.collation;
        const co = requested === undefined ? undefined : `${requested}`;
        if (co !== undefined && !/^[a-z0-9]{3,8}(?:-[a-z0-9]{3,8})*$/i.test(co))
            throw new RangeError("Invalid collation");
        const extensionCo = /(?:^|-)co-(phonebk|eor)(?=$|-[a-z0-9]{2}(?:-|$))/.exec(unicode)?.[1];
        const supports = value => usage === "sort" &&
            (value === "eor" || (german && value === "phonebk"));
        const collation = supports(co) ? co : supports(extensionCo) ? extensionCo : "default";
        const kn = /(?:^|-)kn(?:-(false))?(?=$|-[a-z0-9]{2}(?:-|$))/.exec(unicode);
        const kf = /(?:^|-)kf-(upper|lower|false)(?=$|-[a-z0-9]{2}(?:-|$))/.exec(unicode);
        const numericOption = opts.numeric;
        const numeric = numericOption === undefined ? !!kn && !kn[1] : !!numericOption;
        const caseFirst = choice(opts,"caseFirst",kf?.[1] ?? "false",["upper","lower","false"]);
        const keys = [];
        if (collation === extensionCo) keys.push("co-"+collation);
        if (kf && kf[1] === caseFirst) keys.push("kf-"+caseFirst);
        if (kn && numeric === !kn[1]) keys.push(numeric ? "kn" : "kn-false");
        if (keys.length) locale += "-u-"+keys.join("-");
        const sensitivity = choice(opts,"sensitivity","variant",["base","accent","case","variant"]);
        const punctuation = opts.ignorePunctuation;
        const ignorePunctuation = punctuation === undefined ? thai : !!punctuation;
        const profile = collation === "eor" ? 3 : thai ? 4 : german && usage === "search" ? 2 :
            collation === "phonebk" ? 1 : 0;
        collatorSlots.set(instance,{profile,options:{locale,usage,sensitivity,ignorePunctuation,
            collation,numeric,caseFirst}});
    }

    function sortKey(input,options,profile) {
        let text = input.normalize("NFD");
        // German phonebook and search treat an umlaut as a tailored expansion.
        if (profile === 1 || profile === 2)
            text = text.replace(/[aouAOU]\u0308/g, pair => pair.normalize("NFC"));
        if (profile === 4)
            text = text.replace(/([เ-ไ])([ก-ฮ])/g,"$2$1");
        if (options.numeric) {
            // Decimal digit blocks consist of contiguous groups of ten, including
            // adjacent mathematical digit alphabets. Fold mixed-script runs too.
            text = text.replace(/\p{Nd}/gu, digit => {
                const cp = digit.codePointAt(0);
                if (cp <= 57) return digit;
                let start = cp;
                while (/\p{Nd}/u.test(String.fromCodePoint(start-1))) start--;
                return String((cp-start)%10);
            });
        }
        const primary = [], secondary = [], cases = [], tertiary = [];
        for (let i = 0; i < text.length;) {
            const cp = text.codePointAt(i);
            const char = String.fromCodePoint(cp);
            i += char.length;
            if (options.ignorePunctuation && (/[\p{P}\p{Z}\s]/u.test(char) || (profile === 4 && (char === "ฯ" || char === "ๆ")))) continue;
            if (options.numeric && cp >= 48 && cp <= 57) {
                const start = i-1;
                while (i < text.length && text.charCodeAt(i) >= 48 && text.charCodeAt(i) <= 57) i++;
                const digits = text.slice(start,i).replace(/^0+(?=.)/,"");
                // Length before digits gives exact ordering even beyond Number precision.
                primary.push(collationElements(48).charCodeAt(0),digits.length);
                for (let j = 0; j < digits.length; j++) primary.push(digits.charCodeAt(j));
                continue;
            }
            const elements = collationElements(cp,profile);
            const lower = char.toLowerCase();
            const caseWeight = char !== lower ? 2 : char !== char.toUpperCase() ? 1 : 0;
            if (elements === undefined) {
                primary.push(0x10000 + lower.codePointAt(0));
                secondary.push(5);
                if (caseWeight) cases.push(options.caseFirst === "upper" ? 3-caseWeight : caseWeight);
                tertiary.push(caseWeight);
                continue;
            }
            for (let j = 0; j < elements.length; j += 3) {
                const p = elements.charCodeAt(j), s = elements.charCodeAt(j+1), t = elements.charCodeAt(j+2);
                if (p) {
                    primary.push(p);
                    if (caseWeight) {
                        const weight = t & 0x80 ? 2 : 1;
                        cases.push(options.caseFirst === "upper" ? 3-weight : weight);
                    }
                }
                if (s) secondary.push(s);
                if (t) tertiary.push(t);
            }
        }
        if (/^fr-CA(?:-|$)/.test(options.locale)) secondary.reverse();
        const levels = [primary];
        if (options.sensitivity === "accent" || options.sensitivity === "variant") levels.push(secondary);
        if (options.sensitivity === "case" || (options.sensitivity === "variant" && options.caseFirst !== "false"))
            levels.push(cases);
        if (options.sensitivity === "variant") levels.push(tertiary);
        return levels;
    }

    function compareStrings(left,right,state) {
        const a = `${left}`, b = `${right}`;
        if (a === b) return 0;
        const x = sortKey(a,state.options,state.profile), y = sortKey(b,state.options,state.profile);
        for (let level = 0; level < x.length; level++) {
            const l = x[level], r = y[level];
            for (let i = 0; i < Math.min(l.length,r.length); i++)
                if (l[i] !== r[i]) return l[i] < r[i] ? -1 : 1;
            if (l.length !== r.length) return l.length < r.length ? -1 : 1;
        }
        return 0;
    }

    function collatorState(self) {
        const state = collatorSlots.get(self);
        if (!state) throw new TypeError("Expected Intl.Collator");
        return state;
    }
    const collatorMethods = {
        get compare() {
            const state = collatorState(this);
            return state.bound ??= (a,b) => compareStrings(a,b,state);
        },
        resolvedOptions() { return {...collatorState(this).options}; },
        supportedLocalesOf(locales,options = undefined) {
            const result = new Set();
            forEachLocale(locales,record => { if (supportedBase(record)) result.add(record.tag); },true);
            if (options === null) throw new TypeError("Invalid options");
            if (options !== undefined) choice(Object(options),"localeMatcher","best fit",["lookup","best fit"]);
            return [...result];
        }
    };
    const Collator = wrapConstructor(function Collator() {}, initialize, true);
    Object.defineProperties(Collator,{
        prototype:{writable:false},
        supportedLocalesOf:{configurable:true,writable:true,value:collatorMethods.supportedLocalesOf}
    });
    Object.defineProperties(Collator.prototype,{
        compare:{configurable:true,get:Object.getOwnPropertyDescriptor(collatorMethods,"compare").get},
        resolvedOptions:{configurable:true,writable:true,value:collatorMethods.resolvedOptions},
        [Symbol.toStringTag]:{configurable:true,value:"Intl.Collator"}
    });

    return {Collator, compare(a,b,locales,options) {
        return compareStrings(a,b,collatorState(new Collator(locales,options)));
    }};
})
