import { assert } from "./assert.js";

function fill(str, out) {
    for (let i = 0; i < str.length; i++) out[i] = str.charCodeAt(i) & 0xff;
    return out;
}

for (const str of ["", "café", "\u0101\ud800\udfff", "x".repeat(200) + "\u0203".repeat(200),
                   "a".repeat(16384), "b".repeat(16385)]) {
    const out = new Array(str.length);
    assert(fill(str, out) === out);
    for (let i = 0; i < str.length; i++) assert(out[i], str.charCodeAt(i) & 255);
}
const seen = [];
const proxy = new Proxy([], {set(t, k, v) { seen.push([k, v]); return true; }});
fill("AZ", proxy);
assert(JSON.stringify(seen), '[["0",65],["1",90]]');

const original = Object.getOwnPropertyDescriptor(String.prototype, "charCodeAt");
let gets = 0;
try {
    Object.defineProperty(String.prototype, "charCodeAt", {
        configurable: true, get() { gets++; return () => 511; }
    });
    assert(fill("ab", new Array(2)).join(","), "255,255");
    assert(gets, 2);
} finally {
    Object.defineProperty(String.prototype, "charCodeAt", original);
}
let written;
const out = new Array(2);
try {
    Object.defineProperty(Array.prototype, "1", {
        configurable: true, set(v) { written = v; }
    });
    fill("ab", out);
} finally {
    delete Array.prototype[1];
}
assert(out[0], 97);
assert(written, 98);
assert(!Object.hasOwn(out, 1));
