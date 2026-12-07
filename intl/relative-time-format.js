#include "relative-time-data.js"
#ifdef JX_INTL_TEMPORAL
const relativeLoader = arguments[8], relativeExposePlural = arguments[9];
#elif defined(JX_INTL_DURATION_FORMAT)
const relativeLoader = arguments[9], relativeExposePlural = arguments[10];
#else
const relativeLoader = arguments[7], relativeExposePlural = arguments[8];
#endif
const relativeSlots = new WeakMap(), relativeCache = new Map();
const relativeUnits = ["second","minute","hour","day","week","month","quarter","year"];
const relativeStyles = ["long","short","narrow"];

function relativePatterns(base) {
    if (!base) return;
    if (builtinRelativePatterns[base]) return builtinRelativePatterns[base];
    if (relativeCache.has(base)) return relativeCache.get(base);
    const encoded = relativeLoader(base);
    if (encoded) {
        let data;
        try { data = JSON.parse(encoded); } catch { return; }
        if (Array.isArray(data) && Array.isArray(data[0]) && data[0].length === 24 &&
            Array.isArray(data[1]) && data[0].every(i => Number.isInteger(i) && i >= 0 && i < data[1].length) &&
            data[1].every(row => Array.isArray(row) && row.length === 3 &&
                row.every(forms => forms && typeof forms === "object" &&
                    Object.values(forms).every(v => typeof v === "string")) &&
                typeof row[1].other === "string" && typeof row[2].other === "string")) {
            relativeCache.set(base, data);
            return data;
        }
    }
    if (base.includes("-")) return relativePatterns(base.slice(0,base.lastIndexOf("-")));
}

function initializeRelative(instance, locales, options) {
    let selected;
    forEachLocale(locales, record => {
        if (!selected && relativePatterns(record.base)) selected = record;
    });
    if (options === null) throw new TypeError("Invalid relative time options");
    const opts = options === undefined ? {__proto__: null} : Object(options);
    choice(opts,"localeMatcher","best fit",["lookup","best fit"]);
    const raw = opts.numberingSystem;
    const numberingSystem = raw === undefined ? undefined : `${raw}`;
    if (numberingSystem !== undefined && !/^[a-z0-9]{3,8}(?:-[a-z0-9]{3,8})*$/i.test(numberingSystem))
        throw new RangeError("Invalid numberingSystem");
    const style = choice(opts,"style","long",relativeStyles);
    const numeric = choice(opts,"numeric","always",["always","auto"]);
    const base = selected?.base || (relativePatterns(lookup()) ? lookup() : "en");
    const match = selected ? matchedLocale(base, selected.tag) : base;
    const number = stateOf(new NumberFormat(match + (selected?.nu ? "-u-nu-" + selected.nu : ""),
        {__proto__: null, numberingSystem}));
    // The built-in English profile supplies US English number and phrase data.
    const locale = base === "en" && /^en-US(?:-|$)/.test(selected?.tag || "")
        ? number.options.locale.replace(/^en/,"en-US") : number.options.locale;
    const rule = pluralRuleSets[(pluralMatch(base) || pluralMatch("en")).row[1]];
    relativeSlots.set(instance, {locale,number,rule,patterns:relativePatterns(base),style,numeric});
}

function relativeState(self) {
    const state = relativeSlots.get(self);
    if (!state) throw new TypeError("Expected Intl.RelativeTimeFormat");
    return state;
}

function relativeParts(state, value, unit) {
    value = +value;
    unit = `${unit}`.replace(/s$/, "");
    const index = relativeUnits.indexOf(unit);
    if (index < 0 || !Number.isFinite(value)) throw new RangeError("Invalid relative time");
    const [indices, rows] = state.patterns;
    const row = rows[indices[relativeStyles.indexOf(state.style) * 8 + index]];
    if (state.numeric === "auto" && Object.hasOwn(row[0], value))
        return [{type:"literal", value:row[0][value]}];
    const forms = row[value < 0 || Object.is(value,-0) ? 1 : 2];
    const rounded = magnitude(Math.abs(value),state.number);
    const pattern = forms[pluralCategory(state.rule,rounded)] ?? forms.other;
    const offset = pattern.indexOf("{0}");
    if (offset < 0) return [{type:"literal",value:pattern}];
    const parts = [];
    if (offset) parts.push({type:"literal",value:pattern.slice(0,offset)});
    for (const part of renderRounded(state.number,rounded,[]))
        parts.push({...part,unit});
    if (offset + 3 < pattern.length) parts.push({type:"literal",value:pattern.slice(offset+3)});
    return parts;
}

const RelativeTimeFormat = wrapConstructor(class RelativeTimeFormat {},initializeRelative,5,false);
const relativeMethods = {
    supportedLocalesOf(locales) {
        const result = new Set();
        forEachLocale(locales, ({base,tag}) => { if (relativePatterns(base)) result.add(tag); });
        const options = arguments[1];
        if (options === null) throw new TypeError("Invalid options");
        if (options !== undefined) choice(Object(options),"localeMatcher","best fit",["lookup","best fit"]);
        return [...result];
    },
    resolvedOptions() {
        const {locale,number,style,numeric} = relativeState(this);
        const {numberingSystem} = number.options;
        return {locale,style,numeric,numberingSystem};
    },
    format(value,unit) { return relativeParts(relativeState(this),value,unit).map(p => p.value).join(""); },
    formatToParts(value,unit) { return relativeParts(relativeState(this),value,unit); }
};
Object.defineProperty(RelativeTimeFormat,"supportedLocalesOf",{
    configurable:true,writable:true,value:relativeMethods.supportedLocalesOf
});
Object.defineProperties(RelativeTimeFormat.prototype,{
    format:{configurable:true,writable:true,value:relativeMethods.format},
    formatToParts:{configurable:true,writable:true,value:relativeMethods.formatToParts},
    resolvedOptions:{configurable:true,writable:true,value:relativeMethods.resolvedOptions},
    [Symbol.toStringTag]:{configurable:true,value:"Intl.RelativeTimeFormat"}
});
