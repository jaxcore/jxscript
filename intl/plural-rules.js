// Compiled only with JX_INTL_PLURAL_RULES, inside the number formatter factory.
#include "plural-rule-data.js"
const pluralSlots = new WeakMap();
const pluralCategories = ["zero", "one", "two", "few", "many", "other"];
const pluralDigitKeys = ["minimumIntegerDigits", "minimumFractionDigits", "maximumFractionDigits",
    "minimumSignificantDigits", "maximumSignificantDigits"];
const pluralRoundingKeys = ["roundingIncrement", "roundingMode", "roundingPriority", "trailingZeroDisplay"];

function pluralMatch(tag) {
    let candidate = tag.split(/-[0-9a-z]-/i, 1)[0];
    while (candidate) {
        const row = pluralRuleLocales.find(([languages]) => languages.includes(" " + candidate + " "));
        if (row) return {locale: candidate, row};
        const end = candidate.lastIndexOf("-");
        if (end < 0) break;
        candidate = candidate.slice(0, end);
    }
}

function initializePluralRules(instance, locales, options) {
    let match;
    forEachLocale(locales, ({tag}) => { match ??= pluralMatch(tag); });
    if (options === null) throw new TypeError("Invalid PluralRules options");
    const opts = options === undefined ? {__proto__: null} : Object(options);
    choice(opts, "localeMatcher", "best fit", ["lookup", "best fit"]);
    const type = choice(opts, "type", "cardinal", ["cardinal", "ordinal"]);
    const notation = choice(opts, "notation", "standard", ["standard", "compact", "engineering", "scientific"]);
    const compactDisplay = choice(opts, "compactDisplay", "short", ["short", "long"]);
    match ??= pluralMatch(lookup()) || pluralMatch("en");
    const numberOptions = {__proto__: null, notation, compactDisplay};
    // NumberFormat reads and coerces each digit option in specification order.
    for (const key of [...pluralDigitKeys, ...pluralRoundingKeys])
        Object.defineProperty(numberOptions, key, {get() { return opts[key]; }});
    const number = stateOf(new NumberFormat(match.locale, numberOptions));
    const rule = pluralRuleSets[match.row[type === "cardinal" ? 1 : 2]];
    pluralSlots.set(instance, {locale: match.locale, type, notation, number, rule, range: pluralRangeRules[match.row[3]]});
}

function pluralState(receiver) {
    const state = pluralSlots.get(receiver);
    if (!state) throw new TypeError("Expected Intl.PluralRules");
    return state;
}

// CLDR 47 tests exact small integers and residues modulo powers of ten up to
// one million. Preserve both even when the rounded decimal exceeds 2^53.
function pluralInteger(digits) {
    const significant = digits.replace(/^0+/, "");
    return significant.length > 7 ? 1000000 + Number(significant.slice(-6)) : Number(significant);
}

function pluralCategory(rule, rounded) {
    if (rounded.special) return "other";
    const {integer, fraction, power} = rounded;
    const digits = integer + fraction;
    const point = integer.length + power;
    const i = pluralInteger(point <= 0 ? "" : digits.slice(0, point).padEnd(point, "0"));
    const decimals = point < 0 ? "0".repeat(-point) + digits : digits.slice(point);
    const f = pluralInteger(decimals);
    // All CLDR equality and range predicates used here require integers.
    const n = f === 0 ? i : NaN;
    return rule[1](n, i, decimals.length, f, pluralInteger(decimals.replace(/0+$/, "")), power);
}

const PluralRules = wrapConstructor(class PluralRules {}, initializePluralRules, 4, false);
const pluralMethods = {
    supportedLocalesOf(locales) {
        const result = new Set();
        forEachLocale(locales, ({tag}) => { if (pluralMatch(tag)) result.add(tag); });
        if (arguments[1] === null) throw new TypeError("Invalid options");
        if (arguments[1] !== undefined)
            choice(Object(arguments[1]), "localeMatcher", "best fit", ["lookup", "best fit"]);
        return [...result];
    },
    resolvedOptions() {
        const {locale, type, notation, number, rule} = pluralState(this);
        const result = {locale, type, notation};
        if (notation === "compact") result.compactDisplay = number.options.compactDisplay;
        for (const key of pluralDigitKeys)
            if (number.options[key] !== undefined) result[key] = number.options[key];
        result.pluralCategories = pluralCategories.filter((_, index) => rule[0] & (1 << index));
        for (const key of pluralRoundingKeys) result[key] = number.options[key];
        return result;
    },
    select(value) {
        const {number, rule} = pluralState(this);
        const rounded = magnitude(+value, number);
        return pluralCategory(rule, rounded);
    },
    selectRange(start, end) {
        const {number, rule, range} = pluralState(this);
        if (start === undefined || end === undefined) throw new TypeError("Two range endpoints are required");
        const x = magnitude(start, number), y = magnitude(end, number);
        if (x.special === "nan" || y.special === "nan") throw new RangeError("Invalid range endpoint");
        const first = pluralCategory(rule, x);
        if (!x.special && !y.special && x.integer === y.integer &&
            x.fraction === y.fraction && x.power === y.power) return first;
        if (x.special && x.special === y.special && x.negative === y.negative) return first;
        const last = pluralCategory(rule, y);
        return pluralCategories[range[pluralCategories.indexOf(first) * pluralCategories.length +
                                      pluralCategories.indexOf(last)]];
    }
};
Object.defineProperty(PluralRules, "supportedLocalesOf", {
    configurable: true, writable: true, value: pluralMethods.supportedLocalesOf
});
Object.defineProperties(PluralRules.prototype, {
    resolvedOptions: {configurable: true, writable: true, value: pluralMethods.resolvedOptions},
    selectRange: {configurable: true, writable: true, value: pluralMethods.selectRange},
    select: {configurable: true, writable: true, value: pluralMethods.select},
    [Symbol.toStringTag]: {configurable: true, value: "Intl.PluralRules"}
});
