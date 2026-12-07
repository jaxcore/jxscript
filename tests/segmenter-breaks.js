// Run with a Segmenter-enabled qjs and the libgrapheme 2.0.2 data directory.
import * as std from "qjs:std";

for (const name of ["Grapheme", "Word", "Sentence"]) {
    const file = name + "BreakTest.txt";
    const data = std.loadFile(scriptArgs[1] + "/" + file);
    if (!data) throw Error("Missing " + file);
    const segmenter = new Intl.Segmenter("en", {granularity:name.toLowerCase()});
    let count = 0;
    for (const [line, raw] of data.split("\n").entries()) {
        const rule = raw.split("#", 1)[0].trim();
        if (!rule) continue;
        const expected = rule.split("÷").slice(1, -1).map(group =>
            String.fromCodePoint(...group.trim().split(/\s+/).filter(s => s !== "×")
                .map(s => parseInt(s, 16))));
        const segments = segmenter.segment(expected.join(""));
        const actual = [...segments];
        const fail = () => { throw Error(file + " line " + (line + 1)); };
        if (actual.length !== expected.length) fail();
        let start = 0;
        expected.forEach((text, i) => {
            if (actual[i].segment !== text || actual[i].index !== start) fail();
            for (let j = 0; j < text.length; ++j)
                if (segments.containing(start + j).index !== start) fail();
            start += text.length;
        });
        ++count;
    }
    console.log(name, count, "passed");
}
