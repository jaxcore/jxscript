// Shared by standalone Intl.ListFormat and the Temporal Intl profile.
#include "list-format-data.js"

const listFormatSlots = new WeakMap();
const listFormatTypes = ["conjunction", "disjunction", "unit"];
const listFormatStyles = ["long", "short", "narrow"];

function listLocaleData(locale) {
    const language = locale.split("-")[0];
    if (language === "zh") {
        const traditional = /^zh-Hant(?:-|$)|^zh-(?:TW|HK|MO)(?:-|$)/.test(locale);
        return listLocalePatterns[traditional ? "zh-Hant" : "zh-Hans"];
    }
    return listLocalePatterns[locale] || listLocalePatterns[language] || listLocalePatterns.en;
}

function initializeListFormat(instance, locales, options) {
    let locale;
    forEachLocale(locales, ({base, tag}) => {
        // The US English profile uses the same list data as base English.
        if (locale === undefined && base)
            locale = base === "en" && /^en-US(?:-|$)/.test(tag) ? "en-US" : matchedLocale(base, tag);
    });
    locale ??= lookup();
    if (options !== undefined && (options === null ||
        (typeof options !== "object" && typeof options !== "function")))
        throw new TypeError("Expected list formatting options object");
    const opts = options === undefined ? {__proto__: null} : options;
    choice(opts, "localeMatcher", "best fit", ["best fit", "lookup"]);
    const type = choice(opts, "type", "conjunction", listFormatTypes);
    const style = choice(opts, "style", "long", listFormatStyles);
    const separators = listLocaleData(locale)[type][style === "long" ? 0 : style === "short" ? 1 : 2];
    listFormatSlots.set(instance, {locale, type, style, separators});
}

function listFormatState(instance) {
    const state = listFormatSlots.get(instance);
    if (!state) throw new TypeError("Expected Intl.ListFormat");
    return state;
}

function listStrings(iterable) {
    const result = [];
    if (iterable !== undefined) {
        for (const value of iterable) {
            if (typeof value !== "string") throw new TypeError("Expected a string in the list");
            result.push(value);
        }
    }
    return result;
}

function listSeparator(locale, separator, following) {
    if (locale === "es" || locale.startsWith("es-")) {
        // Spanish conjunctions depend on the sound starting the next item.
        if (separator === " y " && /^(?:i|hi(?![ae]))/i.test(following))
            return " e ";
        if (separator === " o " && /^(?:ho|o|8|11(?:\s|$))/i.test(following))
            return " u ";
    }
    return separator;
}

function listFormatParts(locale, separators, strings) {
    const [pair, start, middle, end] = separators;
    const result = [];
    for (let i = 0; i < strings.length; i++) {
        const value = strings[i];
        if (i > 0) {
            const pattern = strings.length === 2 ? pair : i === 1 ? start :
                i === strings.length - 1 ? end : middle;
            const separator = listSeparator(locale, pattern, value);
            if (separator) result.push({type: "literal", value: separator});
        }
        result.push({type: "element", value});
    }
    return result;
}

const listFormatMethods = {
    supportedLocalesOf(locales) { return supportedLocales(locales, arguments[1], false); },
    resolvedOptions() {
        const {locale, type, style} = listFormatState(this);
        return {locale, type, style};
    },
    format(list) {
        const {locale, separators} = listFormatState(this);
        return listFormatParts(locale, separators, listStrings(list)).map(part => part.value).join("");
    },
    formatToParts(list) {
        const {locale, separators} = listFormatState(this);
        return listFormatParts(locale, separators, listStrings(list));
    }
};
const ListFormat = wrapConstructor(class ListFormat {}, initializeListFormat, 3, false);
Object.defineProperty(ListFormat, "supportedLocalesOf", {
    configurable: true, writable: true, value: listFormatMethods.supportedLocalesOf
});
Object.defineProperties(ListFormat.prototype, {
    resolvedOptions: {configurable: true, writable: true, value: listFormatMethods.resolvedOptions},
    format: {configurable: true, writable: true, value: listFormatMethods.format},
    formatToParts: {configurable: true, writable: true, value: listFormatMethods.formatToParts},
    [Symbol.toStringTag]: {configurable: true, value: "Intl.ListFormat"}
});
