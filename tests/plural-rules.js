// Run with the optional PluralRules build. Covers CLDR branches beyond Test262.
function check(locale, options, cases) {
    const rules = new Intl.PluralRules(locale, options);
    for (const [input, expected] of cases) {
        const actual = rules.select(input);
        if (actual !== expected) throw Error(locale + " " + input + ": expected " + expected + ", got " + actual);
    }
}
check("en", {type:"ordinal"}, [[1,"one"], [2,"two"], [3,"few"], [11,"other"], [21,"one"]]);
check("ar", {}, [[0,"zero"], [1,"one"], [2,"two"], [3,"few"], [11,"many"], [1.5,"other"]]);
check("sr", {}, [[1.2,"few"], [1.12,"other"], [-22,"few"]]);
check("en", {minimumFractionDigits:1}, [[1,"other"]]);
check("en", {minimumFractionDigits:1, trailingZeroDisplay:"stripIfInteger"}, [[1,"one"]]);
check("en", {maximumFractionDigits:0}, [[0.9,"one"], [1.6,"other"]]);
check("fr", {notation:"compact"}, [[1500000,"many"]]);

function checkRange(locale, options, cases) {
    const rules = new Intl.PluralRules(locale, options);
    for (const [start, end, expected] of cases) {
        const actual = rules.selectRange(start, end);
        if (actual !== expected) throw Error(locale + " " + start + ".." + end + ": " + actual);
    }
}
checkRange("ar", {}, [[0, 1, "zero"], [1, 2, "other"], [1, 1, "one"]]);
checkRange("sl", {maximumFractionDigits: 0}, [[1.1, 1.2, "one"], [1, 101, "few"]]);
checkRange("en", {type: "ordinal"}, [[1, 1, "one"], [1, 2, "two"]]);
checkRange("ru", {}, [[1, 9007199254741001n, "one"], [2, "9007199254741002", "few"]]);
