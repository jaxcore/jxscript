#ifdef JX_INTL_TEMPORAL
#define JX_INTL_DURATION_FORMAT
#endif
// Loaded on first access to Intl. The native lookup reads this realm's default.
(function (lookup, createDateFormat, canonicalRegion, createCollator, displayLabel, createInstance, enumerationData) {
    "use strict";
    // CLDR 48 numeric numbering systems, encoded by the code point of zero.
    const digitSets = {__proto__:null,
        adlm:0x1e950, ahom:0x11730, arab:0x660, arabext:0x6f0, bali:0x1b50, beng:0x9e6,
        bhks:0x11c50, brah:0x11066, cakm:0x11136, cham:0xaa50, deva:0x966, diak:0x11950,
        fullwide:0xff10, gara:0x10d40, gong:0x11da0, gonm:0x11d50, gujr:0xae6, gukh:0x16130,
        guru:0xa66, hanidec:'〇一二三四五六七八九', hmng:0x16b50, hmnp:0x1e140, java:0xa9d0, kali:0xa900,
        kawi:0x11f50, khmr:0x17e0, knda:0xce6, krai:0x16d70, lana:0x1a80, lanatham:0x1a90,
        laoo:0xed0, latn:0x30, lepc:0x1c40, limb:0x1946, mathbold:0x1d7ce, mathdbl:0x1d7d8,
        mathmono:0x1d7f6, mathsanb:0x1d7ec, mathsans:0x1d7e2, mlym:0xd66, modi:0x11650, mong:0x1810,
        mroo:0x16a60, mtei:0xabf0, mymr:0x1040, mymrepka:0x116da, mymrpao:0x116d0, mymrshan:0x1090,
        mymrtlng:0xa9f0, nagm:0x1e4f0, newa:0x11450, nkoo:0x7c0, olck:0x1c50, onao:0x1e5f1,
        orya:0xb66, osma:0x104a0, outlined:0x1ccf0, rohg:0x10d30, saur:0xa8d0, segment:0x1fbf0,
        shrd:0x111d0, sind:0x112f0, sinh:0xde6, sora:0x110f0, sund:0x1bb0, sunu:0x11bf0,
        takr:0x116c0, talu:0x19d0, tamldec:0xbe6, telu:0xc66, thai:0xe50, tibt:0xf20,
        tirh:0x114d0, tnsa:0x16ac0, tols:0x11de0, vaii:0xa620, wara:0x118e0, wcho:0x1e2f0
    };
    const slots = new WeakMap();
    function choice(options, key, fallback, allowed) {
        const value = options[key];
        if (value === undefined) return fallback;
        const str = `${value}`;
        if (!allowed.includes(str)) throw new RangeError("Unsupported " + key);
        return str;
    }
    function digits(value, low, high) {
        const n = +value;
        if (!(n >= low && n <= high)) throw new RangeError("Invalid digit count");
        return Math.floor(n);
    }
    function invalidTag() { throw new RangeError("Invalid locale"); }

    // Build locale subtags without consulting replaceable Array prototype methods.
    function subtags(parts, start = 0, end = parts.length) {
        let text = "";
        for (let i = start; i < end; i++) text += (i === start ? "" : "-") + parts[i];
        return text;
    }
    function sorted(values) {
        const list = [...values];
        for (let i = 1; i < list.length; i++) {
            const value = list[i];
            let j = i;
            while (j && list[j - 1] > value) {
                list[j] = list[j - 1];
                j--;
            }
            list[j] = value;
        }
        return list;
    }

    function canonicalBase(parts, end, dateLookup) {
        // The engine lookup also validates language, script, region and variants.
        const language = parts[0];
        if (language === "eng") parts[0] = "en";
        if (language === "fra" || language === "fre") parts[0] = "fr";
        let i = 1;
        if (/^[a-z]{4}$/.test(i < end ? parts[i] : "")) {
            parts[i] = parts[i] === "qaai" ? "Zinh" : parts[i][0].toUpperCase() + parts[i].slice(1);
            i++;
        }
        if (/^(?:[a-z]{2}|[0-9]{3})$/.test(i < end ? parts[i] : "")) {
            parts[i] = canonicalRegion(parts[i].toUpperCase());
            i++;
        }
        const tag = subtags(parts, 0, end);
        const base = dateLookup ? lookup(tag,false) : lookup(tag);
        if (i === end) return {__proto__: null, base, tag};
        const variants = new Set();
        for (let j = i; j < end; j++) {
            const v = parts[j];
            variants.add(v === "heploc" ? "alalc97" : v === "polytoni" ? "polyton" : v);
        }
        return {__proto__: null, base, tag:subtags(parts, 0, i) + "-" + subtags(sorted(variants))};
    }

    function unicodeExtension(parts) {
        const attributes = new Set(), keywords = new Map();
        let i = 0;
        while (i < parts.length && parts[i].length >= 3) attributes.add(parts[i++]);
        while (i < parts.length) {
            const key = parts[i++];
            if (!/^[a-z0-9][a-z]$/.test(key)) invalidTag();
            const start = i;
            while (i < parts.length && parts[i].length >= 3) i++;
            let value = subtags(parts, start, i);
            if (value === "true" || (key === "kn" && value === "yes")) value = "";
            if (key === "ca" && value === "islamicc") value = "islamic-civil";
            if (!keywords.has(key)) keywords.set(key,value);
        }
        let text = subtags(sorted(attributes));
        for (const key of sorted(keywords.keys())) {
            const value = keywords.get(key);
            text += (text ? "-" : "") + key + (value ? "-" + value : "");
        }
        return text;
    }

    function transformExtension(parts) {
        let i = 0;
        while (i < parts.length && !/^[a-z][0-9]$/.test(parts[i])) i++;
        const language = i ? canonicalBase(parts, i).tag.toLowerCase() : "";
        // Compact complete fields into the already-consumed slots.
        let count = 0;
        while (i < parts.length) {
            const key = parts[i++], start = i;
            while (i < parts.length && parts[i].length >= 3) i++;
            if (!/^[a-z][0-9]$/.test(key) || i === start) invalidTag();
            parts[count++] = key + "-" + subtags(parts, start, i);
        }
        parts.length = count;
        return language + (language && count ? "-" : "") + subtags(sorted(parts));
    }

    function parseLocale(tag,dateLookup) {
        if (!tag || /[^a-zA-Z0-9-]/.test(tag)) invalidTag();
        const parts = tag.toLowerCase().split("-");
        let i = 0;
        do { i++; } while (i < parts.length && parts[i].length !== 1);
        const result = canonicalBase(parts, i, dateLookup);
        const extensions = new Map();
        let privateUse = "";
        while (i < parts.length) {
            const key = parts[i++], start = i;
            while (i < parts.length && (key === "x" || parts[i].length !== 1)) {
                if (!parts[i].length || parts[i].length > 8) invalidTag();
                i++;
            }
            if (start === i || extensions.has(key)) invalidTag();
            const values = subtags(parts, start, i);
            if (key === "x") privateUse = "-x-" + values;
            else {
                const suffix = key === "u" ? unicodeExtension(values.split("-")) :
                    key === "t" ? transformExtension(values.split("-")) : values;
                extensions.set(key,suffix);
            }
        }
        result.unicode = extensions.get("u") || "";
        result.nu = /(?:^|-)nu-([a-z0-9]{3,8})(?=$|-[a-z0-9]{2}(?:-|$))/.exec(extensions.get("u") || "")?.[1];
        for (const key of sorted(extensions.keys())) result.tag += "-" + key + "-" + extensions.get(key);
        result.tag += privateUse;
        return result;
    }

#ifdef JX_INTL_LOCALE
    const localeSlots = arguments[arguments.length - 1];
#endif
    function forEachLocale(locales, visit, dateLookup) {
#ifdef JX_INTL_LOCALE
        const single = localeSlots(locales)?.locale;
        if (single !== undefined) {
            visit(parseLocale(single,dateLookup));
            return;
        }
#endif
        if (locales === undefined) return;
        if (locales === null) throw new TypeError("Invalid locales");
        const list = typeof locales === "string" ? [locales] : Object(locales);
        const length = Math.min(Math.floor(+list.length || 0), Number.MAX_SAFE_INTEGER);
        for (let i = 0; i < length; ++i) {
            if (!(i in list)) continue;
            const item = list[i];
            if (item === null || !["string", "object", "function"].includes(typeof item))
                throw new TypeError("Invalid locale");
#ifdef JX_INTL_LOCALE
            visit(parseLocale(localeSlots(item)?.locale ?? `${item}`,dateLookup));
#else
            visit(parseLocale(`${item}`,dateLookup));
#endif
        }
    }

    // Chinese data bundles use script tags even when lookup matched a shorter
    // language or a traditional-Chinese region. Keep the public match separate.
    function matchedLocale(base, tag) {
        if (base === "zh-Hans" && !/^zh-Hans(?:-|$)/.test(tag)) return "zh";
        if (base === "zh-Hant") return /^zh-(?:TW|HK|MO)(?=-|$)/.exec(tag)?.[0] ?? base;
        return base;
    }

    function resolve(locales,dateLookup) {
        let matched;
        forEachLocale(locales, ({base,nu,unicode,tag}) => {
            if (!matched && base) {
                const locale = matchedLocale(base, tag);
                matched = dateLookup ? [base,unicode,nu,locale] : [base,nu,locale];
            }
        },dateLookup);
        return matched || [dateLookup ? lookup(undefined,false) : lookup(), false];
    }

    function roundUp(mode, negative, midpoint, odd) {
        switch (mode) {
        case "ceil": return !negative;
        case "floor": return negative;
        case "expand": return true;
        case "trunc": return false;
        }
        if (midpoint !== 0) return midpoint > 0;
        switch (mode) {
        case "halfCeil": return !negative;
        case "halfFloor": return negative;
        case "halfEven": return odd;
        default: return mode === "halfExpand";
        }
    }

    // Quantize the unsigned decimal coefficient on a grid of increment * 10^exponent.
    function quantize(seq, point, exponent, increment, mode, negative) {
        const cut = point - exponent;
        let kept = cut > 0 ? seq.slice(0,cut).padEnd(cut,"0") : "0";
        // Twice every allowed increment divides 100000. Five digits therefore
        // determine both the remainder and quotient parity, even for huge BigInts.
        const tail = +kept.slice(-5);
        const remainder = tail % increment;
        const guard = cut >= 0 && cut < seq.length ? +seq[cut] : 0;
        const sticky = seq !== "0" && cut + 1 < seq.length;
        if (remainder || guard || sticky) {
            let midpoint = 2*(10*remainder + guard) - 10*increment;
            if (!midpoint && sticky) midpoint = 1;
            let next = tail - remainder;
            if (roundUp(mode,negative,midpoint,Math.floor(tail/increment)%2 === 1))
                next += increment;
            let prefix = kept.slice(0,-5);
            if (next === 100000) {
                let i = prefix.length;
                while (i && prefix[i-1] === "9") i--;
                prefix = (i ? prefix.slice(0,i-1) + String(+prefix[i-1]+1) : "1") +
                    "0".repeat(prefix.length-i);
                next = 0;
            }
            kept = prefix + String(next).padStart(prefix ? 5 : 1,"0");
        }
        return kept.replace(/^0+(?=\d)/,"");
    }

    function magnitude(value, state, range = false) {
        const o = state.options;
        let text;
        if (typeof value === "object" && value !== null) {
            // ToPrimitive with the number hint, including boxed BigInt and strings.
            const exotic = value[Symbol.toPrimitive];
            if (exotic != null) {
                value = exotic.call(value, "number");
            } else {
                let v = typeof value.valueOf === "function" ? value.valueOf() : value;
                if (Object(v) === v && typeof value.toString === "function") v = value.toString();
                value = v;
            }
            if (Object(value) === value) throw new TypeError("Expected a primitive");
        }
        if (typeof value === "bigint") {
            text = String(value);
        } else {
            const n = +value;
            if (!Number.isFinite(n)) return {negative:n < 0, special:Number.isNaN(n) ? "nan" : "infinity"};
            text = typeof value === "string" ? value.trim() : "";
            if (!/^[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:e[+-]?\d+)?$/i.test(text))
                text = Object.is(n,-0) ? "-0" : String(n);
            if (n === 0) text = Object.is(n,-0) ? "-0" : "0";
        }
        const negative = text[0] === "-";
        if (/^[+-]/.test(text)) text = text.slice(1);
        const [mantissa, exponent] = text.toLowerCase().split("e");
        const dot = mantissa.indexOf(".");
        const raw = mantissa.replace(".", "");
        const first = raw.search(/[1-9]/);
        let end = raw.length;
        while (end > first + 1 && raw[end-1] === "0") end--;
        const seq = first < 0 ? "0" : raw.slice(first,end);
        const point = first < 0 ? 1 : (dot < 0 ? mantissa.length : dot) - first +
            Number(exponent || 0) + (o.style === "percent" ? 2 : 0);
        function notationExponent(order) {
            if (o.notation === "scientific") return order;
            if (state.compact) {
                const rule = state.compact.findLast(row => row[0] <= order);
                return rule ? rule[0] : 0;
            }
            const group = 3 * Math.floor(order / 3);
            return o.notation === "engineering" ? group : Math.max(0,Math.min(12,group));
        }
        let power = o.notation === "standard" ? 0 : notationExponent(point-1);
        let rounded = roundMantissa(seq,point-power,o,negative);
        // Rounding 999.9 to 1000 can move the result into the next group.
        if (o.notation !== "standard" && !rounded.zero &&
            rounded.integer.length > Math.max(1,point-power)) {
            const next = notationExponent(power+rounded.integer.length-1);
            if (next !== power) {
                power = next;
                rounded = roundMantissa(seq,point-power,o,negative);
            }
        }
        if (range) rounded.originalZero = first < 0;
        rounded.power = power;
        return rounded;
    }

    function roundMantissa(seq, point, o, negative) {
        let coefficient, scale, minimum;
        if (o.maximumSignificantDigits !== undefined) {
            scale = point - o.maximumSignificantDigits;
            coefficient = quantize(seq,point,scale,1,o.roundingMode,negative);
            const roundedPoint = coefficient === "0" ? 1 : coefficient.length + scale;
            minimum = Math.max(0,o.minimumSignificantDigits-roundedPoint);
            if (o.maximumFractionDigits !== undefined) {
                const fixedMorePrecise = -o.maximumFractionDigits < roundedPoint-o.maximumSignificantDigits;
                if (fixedMorePrecise === (o.roundingPriority === "morePrecision"))
                    coefficient = undefined;
            }
        }
        if (coefficient === undefined) {
            scale = -o.maximumFractionDigits;
            coefficient = quantize(seq,point,scale,o.roundingIncrement,o.roundingMode,negative);
            minimum = o.minimumFractionDigits;
        }
        const zero = coefficient === "0";
        let integer = coefficient, fraction = "";
        if (scale < 0) {
            const padded = coefficient.padStart(1-scale,"0");
            integer = padded.slice(0,scale);
            fraction = padded.slice(scale).replace(/0+$/,"");
        } else if (!zero) integer += "0".repeat(scale);
        if (fraction || o.trailingZeroDisplay !== "stripIfInteger")
            fraction = fraction.padEnd(minimum,"0");
        return {negative,integer,fraction,zero};
    }

    function render(state, value, parts) {
        return renderRounded(state,magnitude(value,state),parts);
    }

    function selectNumberingSystem(option,extension,fallback) {
        return digitSets[option] ? option : digitSets[extension] ? extension : fallback;
    }
    function localizeDigits(value,digits) {
        if (!digits) return value;
        return value.replace(/[0-9]/g, d => typeof digits === "number" ? String.fromCodePoint(digits + +d) : digits[+d]);
    }

    function renderRounded(state,m,parts) {
        const {options:o, data, symbol} = state;
        let text = "";
        function emit(type, value) {
            if (parts) parts.push({type,value});
            else text += value;
        }

        function emitDigits(type,value) {
            emit(type,localizeDigits(value,state.digits));
        }
        function emitSign(type,value) {
            if (data.numberSymbols) {
                const sign = value.match(/^([\u061c\u200e\u200f]*)(.*)$/);
                if (sign[1]) emit("literal",sign[1]);
                emit(type,sign[2]);
                return;
            }
            if (state.arab) emit("literal",type === "plusSign" && o.locale.startsWith("fr") ? "\u200f" : "\u061c");
            emit(type,value);
        }
        if (state.unitPrefix) {
            const name = state.unitPrefix.trimEnd();
            emit("unit",name);
            if (name.length < state.unitPrefix.length) emit("literal",state.unitPrefix.slice(name.length));
        }
        const nonzero = !m.zero && m.special !== "nan";
        let {prefix,suffix} = state;
        if (data.numberSymbols) {
            const leading = prefix.match(/^[\u061c\u200e\u200f]+/)?.[0];
            if (leading) {
                emit("literal",leading);
                prefix = prefix.slice(leading.length);
            }
        }
        let parentheses = false;
        if (o.signDisplay !== "never") {
            if (m.negative && (o.signDisplay === "always" || o.signDisplay === "auto" || nonzero)) {
                // Compact patterns with a magnitude suffix use the regular sign.
                parentheses = o.currencySign === "accounting" && data.accountingParens && !state.arab && !state.named && !(o.notation === "compact" && m.power);
                if (parentheses) emit("literal","(");
                else emitSign("minusSign",data.minusSign);
            } else if (o.signDisplay === "always" || (o.signDisplay === "exceptZero" && nonzero))
                emitSign("plusSign",data.plusSign);
        }

        const french = o.locale.startsWith("fr");
        const canadianFrench = o.locale.startsWith("fr-CA");
        const longCompact = o.compactDisplay === "long" && (o.style !== "currency" || state.named);
        const bareMille = french && !canadianFrench && longCompact && m.power === 3 &&
            m.integer === "1" && !/[1-9]/.test(m.fraction);
        const currency = o.style === "currency";
        function emitAffix(affix) {
            const marker = affix.indexOf(currency ? "¤" : "%");
            if (marker < 0) {
                if (affix) emit("literal",affix);
                return;
            }
            if (marker > 0) emit("literal",affix.slice(0,marker));
            if (currency) emit("currency",symbol);
            else if (state.arab && o.notation !== "compact") {
                emit("percentSign","٪");
                emit("literal","\u061c");
            } else if (data.numberSymbols) {
                const sign = data.percentSign.match(/^([\u061c\u200e\u200f]*)(.*?)([\u061c\u200e\u200f]*)$/);
                if (sign[1]) emit("literal",sign[1]);
                emit("percentSign",sign[2]);
                if (sign[3]) emit("literal",sign[3]);
            } else emit("percentSign",data.percentSign);
            if (marker + 1 < affix.length) emit("literal",affix.slice(marker + 1));
        }
        if (state.arab && !(o.notation === "compact" && m.power)) {
            if (currency && !state.named) { prefix = ""; suffix = "\u00a0¤"; }
            if (o.style === "percent" && o.notation !== "compact") { prefix = ""; suffix = "%"; }
        }
        if (prefix) {
            emitAffix(prefix);
            if (state.spaceAfterCurrency && !m.special) emit("literal","\u00a0");
        }

        if (m.special) emit(m.special,data[m.special]);
        else if (!bareMille) {
            const integer = m.integer.padStart(o.minimumIntegerDigits,"0");
            const {primary,secondary,minimumGrouping} = state;
            const boundary = integer.length-primary;
            if (o.useGrouping && boundary >= minimumGrouping) {
                let pos = boundary % secondary || secondary;
                emitDigits("integer",integer.slice(0,pos));
                while (pos < integer.length) {
                    const width = pos === boundary ? primary : secondary;
                    emit("group",data.group);
                    emitDigits("integer",integer.slice(pos,pos+width));
                    pos += width;
                }
            } else emitDigits("integer",integer);
            const fraction = m.fraction;
            if (fraction) {
                emit("decimal",data.decimal);
                emitDigits("fraction",fraction);
            }
        }
        if (!m.special && (o.notation === "scientific" || o.notation === "engineering")) {
            emit("exponentSeparator",data.exponential || (state.arab ? "اس" : "E"));
            if (m.power < 0) emitSign("exponentMinusSign",data.minusSign);
            emitDigits("exponentInteger",String(Math.abs(m.power)));
        } else if (o.notation === "compact" && m.power) {
            const index = m.power / 3 - 1;
            let label;
            if (state.compact) {
                const [,other,one] = state.compact.find(row => row[0] === m.power);
                const affix = m.integer === "1" && !m.fraction && one ? one : other;
                label = affix.trimStart();
                if (label.length < affix.length) emit("literal",affix.slice(0,affix.length-label.length));
            } else if (longCompact) {
                if (!bareMille) emit("literal"," ");
                if (!french) label = ["thousand","million","billion","trillion"][index];
                else if (!index) label = !canadianFrench && !bareMille && m.integer === "1" ? "millier" : "mille";
                else {
                    label = ["million","milliard","billion"][index-1];
                    if (m.integer !== "1") label += "s";
                }
            } else if (french) {
                emit("literal","\u00a0");
                label = (canadianFrench ? ["k","M","G","T"] : ["k","M","Md","Bn"])[index];
            } else label = ["K","M","B","T"][index];
            emit("compact",label);
        }
        if (state.labels) {
            const singular = !m.special && !m.power && (french ?
                m.integer === "0" || m.integer === "1" : m.integer === "1" && !m.fraction);
#ifdef JX_INTL_DURATION_FORMAT
            let form = singular ? 0 : 1;
            if (!state.named && !m.special && (o.locale === "sr" || o.locale.startsWith("sr-"))) {
                // Serbian uses the visible fraction digits when present.
                const lastTwo = Number((m.fraction || m.integer).slice(-2));
                const last = lastTwo % 10;
                form = last === 1 && lastTwo !== 11 ? 0 :
                    last >= 2 && last <= 4 && (lastTwo < 12 || lastTwo > 14) ? 2 : 1;
            }
            const label = state.labels[form] ?? state.labels[1];
#else
            const label = state.labels[singular ? 0 : 1];
#endif
            const name = label.trimStart();
            if (name.length < label.length) emit("literal",label.slice(0,label.length-name.length));
            emit(state.named ? "currency" : "unit",name);
        }
        if (suffix) {
            if (state.spaceBeforeCurrency && !m.special) emit("literal","\u00a0");
            emitAffix(suffix);
        }
        if (parentheses) emit("literal",")");
        return parts || text;
    }

    function sameParts(a,b) {
        return a.length === b.length && a.every((p,i) => p.type === b[i].type && p.value === b[i].value);
    }

    function rangeEndpoint(state,m) {
        const parts = renderRounded(state,m,[]);
        let end = parts.length, unit = [];
        if (state.named || (state.options.style === "unit" && (state.options.unit !== "percent" ||
            state.options.unitDisplay === "long" || state.options.notation === "compact"))) {
            let i = end-1;
            if (i && parts[i-1].type === "literal") i--;
            unit = parts.slice(i);
            end = i;
        }
        const leadSize = state.unitPrefix ? (state.unitPrefix === state.unitPrefix.trimEnd() ? 1 : 2) : 0;
        const lead = parts.slice(0,leadSize);
        let first = leadSize, last = end;
        while (first < end && !["integer","infinity"].includes(parts[first].type)) first++;
        // French compact "mille" can replace the entire coefficient.
        if (first === end) return {parts, lead, prefix:[], core:parts.slice(leadSize,end), suffix:[], unit};
        while (last > first && !["integer","fraction","infinity","exponentInteger"].includes(parts[last-1].type)) last--;
        return {parts, lead, prefix:parts.slice(leadSize,first), core:parts.slice(first,last), suffix:parts.slice(last,end), unit};
    }

    function numberRange(state,start,end,parts) {
        if (start === undefined || end === undefined) throw new TypeError("Two range endpoints are required");
        const o = state.options;
        const x = magnitude(start,state,true), y = magnitude(end,state,true);
        if (x.special === "nan" || y.special === "nan") throw new RangeError("Invalid range endpoint");
        const a = rangeEndpoint(state,x), b = rangeEndpoint(state,y);
        let text = "";
        function append(items,source) {
            for (const {type,value} of items) {
                if (!parts) {
                    text += value;
                    continue;
                }
                const last = parts[parts.length-1];
                if (type === "literal" && last && last.type === "literal") {
                    last.value += value;
                    if (last.source !== source) last.source = "shared";
                } else parts.push({type,value,source});
            }
        }
        append(a.lead,"shared");
        if ((x.negative === y.negative || (x.originalZero && y.originalZero)) && sameParts(a.parts,b.parts)) {
            const sign = state.arab ? "~" : state.data.approximately;
            // Negative accounting patterns enclose the approximate result themselves.
            if (a.parts[0].value !== "(") append([{type:"approximatelySign",value:sign}],"shared");
            append(a.parts.slice(a.lead.length),"shared");
        } else {
            const affixes = a.prefix.concat(a.suffix);
            const collapse = affixes.reduce((n,p) => n+p.value.length,0) > 1 &&
                sameParts(a.prefix,b.prefix) && sameParts(a.suffix,b.suffix);
            if (collapse) append(a.prefix,"shared");
            append(collapse ? a.core : a.prefix.concat(a.core,a.suffix),"startRange");
            const spaced = (!collapse && affixes.length) ||
                a.core.some(p => p.type === "exponentSeparator" || p.type === "compact");
            const sep = state.data.rangeSeparator;
            append([{type:"literal",value:spaced ? " "+sep.trim()+" " : sep}],"shared");
            append(collapse ? b.core : b.prefix.concat(b.core,b.suffix),"endRange");
            if (collapse) append(a.suffix,"shared");
            if (a.unit.length) {
                // English ranges select 'other'. French one–one selects 'one'.
                const frenchOne = m => !m.special && !m.power && (m.integer === "0" || m.integer === "1");
                const label = state.labels[o.locale.startsWith("fr") && frenchOne(x) && frenchOne(y) ? 0 : 1];
                const name = label.trimStart();
                if (label.length > name.length)
                    append([{type:"literal",value:label.slice(0,label.length-name.length)}],"shared");
                append([{type:state.named ? "currency" : "unit",value:name}],"shared");
            }
        }
        return parts || text;
    }

    function unitRows(base, unit) {
        const direct = lookup(base,null,unit);
        if (direct !== undefined) return [direct];
        const names = unit.split("-per-");
        if (names.length === 2) {
            const numerator = lookup(base,null,names[0]), denominator = lookup(base,null,names[1]);
            if (numerator !== undefined && denominator !== undefined) return [numerator,denominator];
        }
        throw new RangeError("Invalid unit");
    }

    function unitLabels(rows, display) {
        const offset = ["short","narrow","long"].indexOf(display) * 3;
        const labels = rows[0].split("|");
        const per = rows.length === 2 ? rows[1].split("|")[offset+2] : "";
        function expand(pattern) {
            return pattern.includes("{0}") ? pattern : "{0}" + pattern;
        }
        const forms = [labels[offset],labels[offset+1] || labels[offset]];
#ifdef JX_INTL_DURATION_FORMAT
        if (labels.length > 9) forms.push(labels[9 + offset / 3] || forms[1]);
#endif
        return forms.map(form => expand(per).replace("{0}",() => expand(form)).split("{0}"));
    }

    const fallbackSymbol = Symbol("IntlLegacyConstructedSymbol");
    const ordinaryHasInstance = Function.prototype.call.bind(Function.prototype[Symbol.hasInstance]);
    const defineProperty = Object.defineProperty;

    function unwrapFormatter(receiver, ctor, slots) {
        if (!slots.has(receiver) && ordinaryHasInstance(ctor, receiver))
            return receiver[fallbackSymbol];
        return receiver;
    }

    function wrapConstructor(target, initialize, id, callable = true, legacy = false) {
        const construct = (_, args, newTarget) => {
            const instance = createInstance(newTarget, id);
            initialize(instance, args[0], args[1]);
            return instance;
        };
        const ctor = new Proxy(target, callable ? {
            construct,
            apply(_, receiver, args) {
                const formatter = construct(target, args, ctor);
                if (legacy && ordinaryHasInstance(ctor, receiver)) {
                    defineProperty(receiver, fallbackSymbol, {
                        __proto__: null, value: formatter,
                        writable: false, enumerable: false, configurable: false
                    });
                    return receiver;
                }
                return formatter;
            }
        } : {construct});
        Object.defineProperty(target.prototype, "constructor", {value:ctor});
        return ctor;
    }

    function initializeNumberFormat(instance, locales, options) {
        const [base, extension, locale = base] = resolve(locales);
        if (options === null) throw new TypeError("Invalid options");
        const opts = options === undefined ? {__proto__: null} : Object(options);
        choice(opts,"localeMatcher","best fit",["best fit","lookup"]);
        const option = opts.numberingSystem;
        const ns = option === undefined ? undefined : `${option}`;
        if (ns !== undefined && !/^[a-z0-9]{3,8}(?:-[a-z0-9]{3,8})*$/i.test(ns))
            throw new RangeError("Invalid numberingSystem");
        const style = choice(opts,"style","decimal",["decimal","percent","currency","unit"]);
        let currency = opts.currency;
        if (currency !== undefined) {
            currency = `${currency}`;
            if (!/^[a-z]{3}$/i.test(currency)) throw new RangeError("Invalid currency");
            currency = currency.toUpperCase();
        } else if (style === "currency") throw new TypeError("Currency is required");
        const display = choice(opts,"currencyDisplay","symbol",["symbol","narrowSymbol","code","name"]);
        const currencySign = choice(opts,"currencySign","standard",["standard","accounting"]);
        let unit = opts.unit;
        let rows;
        if (unit !== undefined) {
            unit = `${unit}`;
            // Validate the identifier before reading the next observable option.
            rows = unitRows(base,unit);
        } else if (style === "unit") throw new TypeError("Unit is required");
        const unitDisplay = choice(opts,"unitDisplay","short",["short","narrow","long"]);
        const named = style === "currency" && display === "name";
        const data = named ? lookup(base,currency,true) : lookup(base,currency || "");
        const numberingSystem = selectNumberingSystem(ns,extension,data.defaultDigits);
        if (data.numberSymbols) {
            const symbols = JSON.parse(data.numberSymbols);
            Object.assign(data,symbols[numberingSystem] || symbols.latn);
        }
        const arab = numberingSystem === "arab" && !data.numberSymbols;
        if (arab) {
            data.group = "٬";
            data.decimal = "٫";
        }
        let labels;
        let unitPrefix;
        if (style === "unit") {
#ifdef JX_INTL_DURATION_FORMAT
            const forms = unitLabels(rows,unitDisplay);
            unitPrefix = forms[0][0];
            labels = forms.map(form => form[1]);
#else
            const [one,other] = unitLabels(rows,unitDisplay);
            unitPrefix = one[0];
            labels = [one[1],other[1]];
#endif
        }
        if (named) {
            const [prefix,one,other,suffix] = (data.currencyName ?? currency).split("^");
            const namePrefix = data.currencyNameSpace + prefix;
            labels = suffix === undefined ? [namePrefix,namePrefix] :
                [namePrefix+one+suffix,namePrefix+other+suffix];
        }
        const notation = choice(opts,"notation","standard",["standard","compact","scientific","engineering"]);
        const minor = notation === "standard" && style === "currency" ? +(data.currencyDigits ?? 2) : 0;
        const minInteger = opts.minimumIntegerDigits;
        const minimumIntegerDigits = minInteger === undefined ? 1 : digits(minInteger,1,21);
        let min = opts.minimumFractionDigits, max = opts.maximumFractionDigits;
        let minSig = opts.minimumSignificantDigits, maxSig = opts.maximumSignificantDigits;
        const rawIncrement = opts.roundingIncrement;
        const roundingIncrement = rawIncrement === undefined ? 1 : digits(rawIncrement,1,5000);
        if (![1,2,5,10,20,25,50,100,200,250,500,1000,2000,2500,5000].includes(roundingIncrement))
            throw new RangeError("Invalid rounding increment");
        const roundingMode = choice(opts,"roundingMode","halfExpand",
            ["ceil","floor","expand","trunc","halfCeil","halfFloor","halfExpand","halfTrunc","halfEven"]);
        let roundingPriority = choice(opts,"roundingPriority","auto",["auto","morePrecision","lessPrecision"]);
        const trailingZeroDisplay = choice(opts,"trailingZeroDisplay","auto",["auto","stripIfInteger"]);
        if (notation === "compact" && roundingPriority === "auto" &&
            [min,max,minSig,maxSig].every(v => v === undefined)) {
            min = max = 0;
            minSig = 1;
            maxSig = 2;
            roundingPriority = "morePrecision";
        }
        const significant = minSig !== undefined || maxSig !== undefined || roundingPriority !== "auto";
        const fixed = !significant || roundingPriority !== "auto";
        if (significant) {
            minSig = minSig === undefined ? 1 : digits(minSig,1,21);
            maxSig = maxSig === undefined ? 21 : digits(maxSig,minSig,21);
        }
        if (fixed) {
            const defaultMax = (style === "unit" || style === "decimal" || (style === "currency" && notation !== "standard")) && roundingIncrement === 1 ? 3 : minor;
            if (min !== undefined) min = digits(min,0,100);
            if (max !== undefined) max = digits(max,0,100);
            min ??= Math.min(minor,max ?? minor);
            max ??= Math.max(defaultMax,min);
            if (max < min) throw new RangeError("Invalid fraction digit range");
        }
        if (roundingIncrement !== 1) {
            if (significant) throw new TypeError("Rounding increments require fraction digits");
            if (min !== max) throw new RangeError("Rounding increments require equal fraction digit limits");
        }
        const compactDisplay = choice(opts,"compactDisplay","short",["short","long"]);
        let grouping = opts.useGrouping;
        if (grouping === undefined || grouping === "true" || grouping === "false") grouping = notation === "compact" ? "min2" : "auto";
        else if (!grouping) grouping = false;
        else if (grouping === true) grouping = "always";
        else grouping = choice({useGrouping:grouping},"useGrouping","auto",["auto","min2","always"]);
        const o = {__proto__: null, locale:locale + (extension === numberingSystem ? "-u-nu-"+extension : ""),
            numberingSystem, style};
        if (style === "currency") Object.assign(o,{currency,currencyDisplay:display,currencySign});
        if (style === "unit") Object.assign(o,{unit,unitDisplay});
        o.minimumIntegerDigits = minimumIntegerDigits;
        if (fixed) Object.assign(o,{minimumFractionDigits:min,maximumFractionDigits:max});
        if (significant) Object.assign(o,{minimumSignificantDigits:minSig,maximumSignificantDigits:maxSig});
        Object.assign(o,{useGrouping:grouping,notation});
        if (notation === "compact") o.compactDisplay = compactDisplay;
        Object.assign(o,{
            signDisplay:choice(opts,"signDisplay","auto",["auto","always","never","exceptZero","negative"]),
            roundingIncrement,roundingMode,roundingPriority,trailingZeroDisplay});
        const symbol = display === "code" ? currency :
            (display === "narrowSymbol" ? data.currencyNarrow : undefined) ?? data.currencySymbols ?? currency;
        const longForm = compactDisplay === "long" && (style !== "currency" || named);
        const rules = notation === "compact" ? lookup(base,longForm ? 1 : 0) : undefined;
        const compact = rules && JSON.parse(rules);
        const pattern = style === "currency" && !named ? (compact ? data.compactCurrency : data.currencyPattern) : style === "percent" ? data.percentPattern : "";
        // Unscaled percent units use the locale's percent spacing outside compact notation.
        if (style === "unit" && unit === "percent" && unitDisplay !== "long" && notation !== "compact") {
            const percentSuffix = data.percentPattern.split(/[#0.,]+/)[1];
            labels = [percentSuffix,percentSuffix];
        }
        let [prefix,suffix] = pattern.split(/[#0.,]+/);
        if (notation === "compact" && style === "percent" && (base === "fr" || base === "de" || base === "de-DE")) suffix = " %";
        const spaceAfterCurrency = style === "currency" && prefix.endsWith("¤") && (/[a-z]$/i.test(symbol) || data.currencyLetterEndings.includes(symbol.slice(-1)));
        const spaceBeforeCurrency = !!data.numberSymbols && style === "currency" && suffix?.startsWith("¤") && /^\p{L}/u.test(symbol);
        const primary = +data.grouping[0], secondary = +data.grouping[1];
        const minimumGrouping = grouping === "auto" ? +data.grouping[2] : grouping === "min2" ? 2 : 1;
        slots.set(instance,{data,compact,arab,digits:numberingSystem === "latn" ? null : digitSets[numberingSystem],primary,secondary,minimumGrouping,labels,unitPrefix,named,options:o,symbol,prefix,suffix,spaceAfterCurrency,spaceBeforeCurrency});
    }
    function stateOf(self) {
        const state = slots.get(self);
        if (!state) throw new TypeError("Expected Intl.NumberFormat");
        return state;
    }
    function supportedLocales(locales,options,dateLookup) {
        const supported = new Set();
        forEachLocale(locales, ({base,tag}) => { if (base) supported.add(tag); },dateLookup);
        if (options === null) throw new TypeError("Invalid options");
        if (options !== undefined) choice(Object(options),"localeMatcher","best fit",["best fit","lookup"]);
        return [...supported];
    }
    const methods = {
        supportedLocalesOf(locales, options = undefined) { return supportedLocales(locales,options,false); },
        get format() {
            const state = stateOf(unwrapFormatter(this, NumberFormat, slots));
            return state.bound ??= value => render(state,value);
        },
        formatRange(start,end) { return numberRange(stateOf(this),start,end); },
        formatRangeToParts(start,end) { return numberRange(stateOf(this),start,end,[]); },
        formatToParts(value) { return render(stateOf(this),value,[]); },
        resolvedOptions() { return {...stateOf(unwrapFormatter(this, NumberFormat, slots)).options}; }
    };
    const NumberFormat = wrapConstructor(function NumberFormat() {}, initializeNumberFormat, 0, true, true);
    Object.defineProperties(NumberFormat,{
        prototype:{writable:false},
        supportedLocalesOf:{configurable:true,writable:true,value:methods.supportedLocalesOf}
    });
    Object.defineProperties(NumberFormat.prototype,{
        format:{configurable:true,get:Object.getOwnPropertyDescriptor(methods,"format").get},
        formatRange:{configurable:true,writable:true,value:methods.formatRange},
        formatRangeToParts:{configurable:true,writable:true,value:methods.formatRangeToParts},
        formatToParts:{configurable:true,writable:true,value:methods.formatToParts},
        resolvedOptions:{configurable:true,writable:true,value:methods.resolvedOptions},
        [Symbol.toStringTag]:{configurable:true,value:"Intl.NumberFormat"}
    });
    // The native numeric methods share the realm's intrinsic constructor even
    // if page code replaces globalThis.Intl or changes its public prototype.
    const displaySlots = new WeakMap();
    const builtinFrenchLabels = displayLabel("calendar/fr/gregory") !== undefined;
    let cardFrenchLabels;
    function hasFrenchLabels(locale) {
        if (builtinFrenchLabels || cardFrenchLabels) return true;
        const labels = lookup(locale, null);
        if (!labels) return false;
        cardFrenchLabels = JSON.parse(labels);
        return true;
    }
    function getDisplayLabel(key) {
        return cardFrenchLabels?.[key] ?? displayLabel(key);
    }
    function displayLocales(locales) {
        const tags = new Set();
        forEachLocale(locales, ({base,tag}) => {
            if (base && (/^en(?:-|$)/.test(tag) ||
                (/^fr(?:-|$)/.test(tag) && hasFrenchLabels(base)))) tags.add(tag);
        }, true);
        return [...tags];
    }
    function initializeDisplayNames(instance, locales, options) {
        const tags = displayLocales(locales);
        if (options == null) throw new TypeError("DisplayNames options required");
        choice(options,"localeMatcher","best fit",["lookup","best fit"]);
        const style = choice(options,"style","long",["long","short","narrow"]);
        const type = choice(options,"type",undefined,["language","region","script","currency","calendar","dateTimeField"]);
        if (!type) throw new TypeError("DisplayNames type required");
        const fallback = choice(options,"fallback","code",["code","none"]);
        const languageDisplay = choice(options,"languageDisplay","dialect",["dialect","standard"]);
        const tag = tags[0] || lookup(undefined,false);
        let locale = /^en-US(?:-|$)/.test(tag) ? "en-US" : "en";
        if (/^fr(?:-|$)/.test(tag) && hasFrenchLabels(tag))
            locale = lookup("fr", false) ? "fr" : "fr-CA";
        const state = {locale,style,type,fallback};
        if (type === "language") state.languageDisplay = languageDisplay;
        displaySlots.set(instance,state);
    }
    const DisplayNames = wrapConstructor(class DisplayNames {
        constructor(locales, options) {}

        static supportedLocalesOf(locales, options = undefined) {
            const tags = displayLocales(locales);
            if (options === null) throw new TypeError("Invalid options");
            if (options !== undefined) choice(options,"localeMatcher","best fit",["lookup","best fit"]);
            return tags;
        }
        resolvedOptions() {
            if (!displaySlots.has(this)) throw new TypeError("Expected Intl.DisplayNames");
            return {...displaySlots.get(this)};
        }
        of(value) {
            const state = displaySlots.get(this);
            if (!state) throw new TypeError("Expected Intl.DisplayNames");
            let code = `${value}`;
            const {type,locale,style} = state;
            if (type === "language") {
                if (/(?:^|-)[a-z0-9](?:-|$)/i.test(code)) invalidTag();
                code = parseLocale(code,true).tag;
            } else if (type === "region" && /^(?:[a-z]{2}|[0-9]{3})$/i.test(code)) code = code.toUpperCase();
            else if (type === "currency" && /^[a-z]{3}$/i.test(code)) code = code.toUpperCase();
            else if (type === "script" && /^[a-z]{4}$/i.test(code)) code = code[0].toUpperCase()+code.slice(1).toLowerCase();
            else if (type === "calendar" && /^[a-z0-9]{3,8}(?:-[a-z0-9]{3,8})*$/i.test(code)) code = code.toLowerCase();
            else if (!(type === "dateTimeField" && ["era","year","quarter","month","weekOfYear","weekday","day","dayPeriod","hour","minute","second","timeZoneName"].includes(code)))
                throw new RangeError("Invalid display name code");
            const prefix = state.languageDisplay === "standard" ? "s/" : "";
            const key = prefix+type+"/"+locale.slice(0,2)+"/"+code;
            return (style === "long" ? undefined : getDisplayLabel(style+"/"+key)) ?? getDisplayLabel(key) ??
                (state.fallback === "code" ? code : undefined);
        }
    }, initializeDisplayNames, 1, false);
    Object.defineProperty(DisplayNames.prototype,Symbol.toStringTag,{configurable:true,value:"Intl.DisplayNames"});
    const {supportedValuesOf} = {
        supportedValuesOf(key) {
            switch (`${key}`) {
            case "calendar":
#ifdef JX_INTL_TEMPORAL
                return enumerationData(3).sort();
#else
                return enumerationData(3)?.sort() ?? ["gregory", "iso8601"];
#endif
            case "collation": return ["eor", "phonebk"];
            case "currency": return enumerationData(0);
            case "numberingSystem": return Object.keys(digitSets).sort();
            case "unit":
                return enumerationData(1).split("|").filter(unit => unit && !unit.includes("-per-")).sort();
            case "timeZone": {
                const zones = new Set(enumerationData(2));
                zones.add("UTC");
                for (let i = 1; i <= 14; i++) {
                    if (i <= 12) zones.add("Etc/GMT+" + i);
                    zones.add("Etc/GMT-" + i);
                }
                return [...zones].sort();
            }
            default: throw new RangeError("Invalid Intl key");
            }
        }
    };
#ifdef JX_INTL_DURATION_FORMAT
    const durationRecord = arguments[7];
#ifndef JX_INTL_TEMPORAL
    const exposeListFormat = arguments[8];
#endif
#endif
#if defined(JX_INTL_DURATION_FORMAT) || defined(JX_INTL_LIST_FORMAT)
#include "list-format.js"
#endif
#ifdef JX_INTL_DURATION_FORMAT
#include "duration-format.js"
#endif
    let dates, collation;
    function collatorService() {
        return collation ??= createCollator(forEachLocale,choice,() => lookup(undefined,true), wrapConstructor);
    }
#ifdef JX_INTL_PLURAL_RULES
#include "plural-rules.js"
#endif
#ifdef JX_INTL_RELATIVE_TIME_FORMAT
#include "relative-time-format.js"
#endif
    function dateService() { return dates ??= createDateFormat(locales => resolve(locales,true), choice, supportedLocales, selectNumberingSystem, digitSets, localizeDigits, wrapConstructor, unwrapFormatter); }
    return function (value, locales, options, dateMethod) {
        // String locale casing uses the first request, even without formatting data.
        if (arguments.length === 2) {
            let first;
            forEachLocale(locales, ({tag}) => { first ??= tag; });
            return first;
        }
        if (arguments.length === 1) {
            if (value === 0) return NumberFormat;
            if (value === 1) return DisplayNames;
#ifdef JX_INTL_PLURAL_RULES
#ifdef JX_INTL_RELATIVE_TIME_FORMAT
            if (value === 5) return RelativeTimeFormat;
#endif
            if (value === 4) return PluralRules;
#endif
#ifdef JX_INTL_DURATION_FORMAT
            if (value === 2) return DurationFormat;
#endif
#if defined(JX_INTL_DURATION_FORMAT) || defined(JX_INTL_LIST_FORMAT)
            if (value === 3) return ListFormat;
#endif
            return value === true ? collatorService().Collator : dateService().DateTimeFormat;
        }
        // The string method passes its converted second string; date methods pass an integer ID.
        if (arguments.length === 4 && typeof dateMethod === "string")
            return collatorService().compare(value,dateMethod,locales,options);
#ifdef JX_INTL_TEMPORAL
        if (arguments.length === 4 && dateMethod === 5) {
            const formatter = new DurationFormat(locales, options);
            return durationFormatText(durationFormatState(formatter),value);
        }
#endif
        if (arguments.length === 4) return dateService().formatDate(value, locales, options, dateMethod);
        if (arguments.length) {
            const formatter = new NumberFormat(locales, options);
            return render(stateOf(formatter), value);
        }
        return Object.defineProperties({},{
#ifdef JX_INTL_RELATIVE_TIME_FORMAT
            RelativeTimeFormat:{configurable:true,writable:true,value:RelativeTimeFormat},
            ...(relativeExposePlural ? {PluralRules:{configurable:true,writable:true,value:PluralRules}} : {}),
#elif defined(JX_INTL_PLURAL_RULES)
            PluralRules:{configurable:true,writable:true,value:PluralRules},
#endif
            supportedValuesOf:{configurable:true,writable:true,value:supportedValuesOf},
            DisplayNames:{configurable:true,writable:true,value:DisplayNames},
            NumberFormat:{configurable:true,writable:true,value:NumberFormat},
#ifdef JX_INTL_DURATION_FORMAT
            DurationFormat:{configurable:true,writable:true,value:DurationFormat},
#endif
#if defined(JX_INTL_DURATION_FORMAT) && !defined(JX_INTL_TEMPORAL)
            ...(exposeListFormat ? {ListFormat:{configurable:true,writable:true,value:ListFormat}} : {}),
#elif defined(JX_INTL_TEMPORAL) || defined(JX_INTL_LIST_FORMAT)
            ListFormat:{configurable:true,writable:true,value:ListFormat},
#endif
            [Symbol.toStringTag]:{configurable:true,value:"Intl"}
        });
    };
})
