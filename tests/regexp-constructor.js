import { assert } from "./assert.js";

// Snapshot the original matcher before a subclass prototype getter can change it.
const original = /old/i;
const target = Object.defineProperty(function () {}.bind(null), "prototype", {
    get() {
        original.compile("new", "g");
        return RegExp.prototype;
    }
});
const copy = Reflect.construct(RegExp, [original], target);
assert(original.source, "new");
assert(copy.source, "old");
assert(copy.flags, "i");
assert(copy.test("OLD"), true);
