// Shared by the standalone duration formatter and the Temporal profile.

const durationFormatSlots = new WeakMap();
const durationFormatUnits = [
    "years", "months", "weeks", "days", "hours", "minutes", "seconds",
    "milliseconds", "microseconds", "nanoseconds"
];
const durationUnitStyles = listFormatStyles;
const durationHour = 4, durationMinute = 5, durationSecond = 6;
const durationToBigInt = BigInt;
const isClockStyle = style => style === "numeric" || style === "2-digit";

function initializeDurationFormat(instance, locales, options) {
    const [base, extension, match = base] = resolve(locales);
    if (options === null) throw new TypeError("Invalid options");
    const opts = options === undefined ? {__proto__: null} : Object(options);
    choice(opts, "localeMatcher", "best fit", ["best fit", "lookup"]);
    const ns = opts.numberingSystem;
    const requested = ns === undefined ? undefined : `${ns}`;
    if (requested !== undefined && !/^[a-z0-9]{3,8}(?:-[a-z0-9]{3,8})*$/i.test(requested))
        throw new RangeError("Invalid numberingSystem");
    const numberingSystem = selectNumberingSystem(requested, extension, lookup(base, "").defaultDigits);
    const locale = extension === numberingSystem ? match + "-u-nu-" + extension : match;
    const style = choice(opts, "style", "short", [...durationUnitStyles, "digital"]);
    const resolved = {__proto__: null, locale, numberingSystem, style};
    const {clock, unit: unitPatterns} = listLocaleData(base);
    const [hourDigits, hourMinuteSeparator, minuteSecondSeparator] = clock;
    const styles = [], displays = [];
    let previous = "";
    for (const [index, unit] of durationFormatUnits.entries()) {
        const clock = index >= durationHour && index <= durationSecond;
        const subsecond = index > durationSecond;
        const allowed = clock ? [...durationUnitStyles, "numeric", "2-digit"] :
            subsecond ? [...durationUnitStyles, "numeric"] : durationUnitStyles;
        let selected = choice(opts, unit, undefined, allowed);
        let defaultDisplay = "always";
        if (selected === undefined) {
            if (style === "digital") {
                selected = index >= durationHour ? "numeric" : "short";
                defaultDisplay = clock ? "always" : "auto";
            } else if (isClockStyle(previous) || previous === "fractional") {
                selected = "numeric";
                defaultDisplay = clock ? "always" : "auto";
            } else {
                selected = style;
                defaultDisplay = "auto";
            }
        }
        if (subsecond && selected === "numeric") {
            selected = "fractional";
            defaultDisplay = "auto";
        }
        const key = unit + "Display";
        const display = choice(opts, key, defaultDisplay, ["auto", "always"]);
        if ((selected === "fractional" && display === "always") ||
            (previous === "fractional" && selected !== "fractional") ||
            (isClockStyle(previous) && !isClockStyle(selected) && selected !== "fractional"))
            throw new RangeError("Invalid duration style or display for " + unit);
        if ((index === durationHour && hourDigits === 2 && selected === "numeric") ||
            ((index === durationMinute || index === durationSecond) && isClockStyle(previous)))
            selected = "2-digit";
        resolved[unit] = selected === "fractional" ? "numeric" : selected;
        resolved[key] = display;
        styles.push(selected);
        displays.push(display);
        previous = selected;
    }
    const digits = opts.fractionalDigits;
    if (digits !== undefined) {
        const count = +digits;
        if (!(count >= 0 && count <= 9))
            throw new RangeError("Invalid fractionalDigits");
        resolved.fractionalDigits = Math.floor(count);
    }
    const separators = unitPatterns[durationUnitStyles.indexOf(style === "digital" ? "short" : style)];
    durationFormatSlots.set(instance, {
        resolved, base, styles, displays, separators, hourMinuteSeparator, minuteSecondSeparator
    });
}

function durationFormatState(instance) {
    const state = durationFormatSlots.get(instance);
    if (!state) throw new TypeError("Expected Intl.DurationFormat");
    return state;
}

function durationDecimal(fields, index) {
    // Preserve every digit of large units and fractions until NumberFormat truncates.
    let scaled = durationToBigInt(fields[index]);
    for (let i = index + 1; i < fields.length; i++)
        scaled = scaled * 1000n + durationToBigInt(fields[i]);
    if (!scaled) return 0;
    const digits = 3 * (fields.length - index - 1);
    const negative = scaled < 0n;
    const text = String(negative ? -scaled : scaled).padStart(digits + 1, "0");
    return (negative ? "-" : "") + text.slice(0, -digits) + "." + text.slice(-digits);
}

function durationNumberParts(state, index, value, showSign, withFraction) {
    const unit = durationFormatUnits[index].slice(0, -1);
    const style = state.styles[index];
    const opts = {__proto__: null, numberingSystem: state.resolved.numberingSystem,
        signDisplay: showSign ? "auto" : "never"};
    if (isClockStyle(style)) {
        opts.useGrouping = false;
        opts.minimumIntegerDigits = style === "2-digit" ? 2 : 1;
    } else {
        opts.style = "unit";
        opts.unit = unit;
        opts.unitDisplay = style;
    }
    if (withFraction) {
        const digits = state.resolved.fractionalDigits;
        opts.minimumFractionDigits = digits ?? 0;
        opts.maximumFractionDigits = digits ?? 9;
        opts.roundingMode = "trunc";
    }
    const number = new NumberFormat(state.resolved.locale, opts);
    return render(stateOf(number), value, []).map(part => ({...part, unit}));
}

function durationClockParts(state, fields, first, showSign, negative) {
    const seconds = state.styles[durationSecond + 1] === "fractional" ?
        durationDecimal(fields, durationSecond) : fields[durationSecond];
    const showHours = first === durationHour &&
        (fields[durationHour] !== 0 || state.displays[durationHour] === "always");
    const showSeconds = seconds !== 0 || state.displays[durationSecond] === "always";
    const showMinutes = first <= durationMinute &&
        (fields[durationMinute] !== 0 || state.displays[durationMinute] === "always" || (showHours && showSeconds));
    const parts = [];
    for (const [index, show, raw, separator] of [
        [durationHour, showHours, fields[durationHour], ""],
        [durationMinute, showMinutes, fields[durationMinute], state.hourMinuteSeparator],
        [durationSecond, showSeconds, seconds, state.minuteSecondSeparator]
    ]) {
        if (!show) continue;
        if (parts.length && separator) parts.push({type: "literal", value: separator});
        const value = raw === 0 && showSign && negative ? -0 : raw;
        parts.push(...durationNumberParts(state, index, value, showSign, index === durationSecond));
        showSign = false;
    }
    return parts;
}

function durationFormatParts(state, input) {
    const fields = durationRecord(input);
    const negative = fields.some(value => value < 0);
    const groups = [];
    for (let i = 0; i < fields.length; i++) {
        const showSign = groups.length === 0;
        if (isClockStyle(state.styles[i])) {
            const clock = durationClockParts(state, fields, i, showSign, negative);
            if (clock.length) groups.push(clock);
            break;
        }
        const withFraction = state.styles[i + 1] === "fractional";
        let value = withFraction ? durationDecimal(fields, i) : fields[i];
        if (value !== 0 || state.displays[i] === "always") {
            if (value === 0 && showSign && negative) value = -0;
            groups.push(durationNumberParts(state, i, value, showSign, withFraction));
        }
        if (withFraction) break;
    }
    const strings = groups.map(parts => parts.map(part => part.value).join(""));
    const list = listFormatParts(state.base, state.separators, strings);
    let group = 0;
    return list.flatMap(part => part.type === "element" ? groups[group++] : [part]);
}

function durationFormatText(state, input) {
    return durationFormatParts(state, input).map(part => part.value).join("");
}

const durationFormatMethods = {
    supportedLocalesOf(locales) { return supportedLocales(locales,arguments[1],false); },
    resolvedOptions() { return {...durationFormatState(this).resolved}; },
    format(duration) { return durationFormatText(durationFormatState(this),duration); },
    formatToParts(duration) { return durationFormatParts(durationFormatState(this),duration); }
};
const DurationFormat = wrapConstructor(class DurationFormat {}, initializeDurationFormat, 2, false);
Object.defineProperty(DurationFormat, "supportedLocalesOf", {
    configurable: true, writable: true, value: durationFormatMethods.supportedLocalesOf
});
Object.defineProperties(DurationFormat.prototype, {
    resolvedOptions: {configurable: true, writable: true, value: durationFormatMethods.resolvedOptions},
    format: {configurable: true, writable: true, value: durationFormatMethods.format},
    formatToParts: {configurable: true, writable: true, value: durationFormatMethods.formatToParts},
    [Symbol.toStringTag]: {configurable: true, value: "Intl.DurationFormat"}
});
