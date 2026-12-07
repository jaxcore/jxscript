/*---
description: Successful matches update legacy captures in the executing realm
features: [legacy-regexp]
flags: [module]
---*/
import { assert, assertThrows } from "./assert.js";

const R = RegExp;
assert(R.lastMatch, "");
const subject = "😀abcdefghij!";
/(a)(b)(c)(d)(e)(f)(g)(h)(i)(j)/.exec(subject);
assert(R.input, subject);
assert(R.leftContext, "😀");
assert(R.rightContext, "!");
assert(R.lastMatch, "abcdefghij");
assert(R.$1, "a");
assert(R.$9, "i");
assert(R.lastParen, "j");
R.$_ = 17;
assert(R.input, "17");
assert(R.$1, "a");
/(never)/.test(subject);
assert(R.lastMatch, "abcdefghij");

const foreign = $262.createRealm().global;
const rx = new foreign.RegExp("(foreign)");
rx.exec("foreign");
R.prototype.exec.call(rx, "foreigner");
assert(foreign.RegExp.input, "foreign");
assert(R.input, "17");

class Child extends R {}
new Child("(a)").test("a");
assertThrows(TypeError, () => R.input);
assertThrows(TypeError, () => R.$1);
R.input = "reset";
assert(R.$_, "reset");
assertThrows(TypeError, () => R.lastMatch);

"😀xay".replace(/(x|y)/g, "");
assert(R.lastMatch, "y");
assert(R.leftContext, "😀xa");
assert(R.$1, "y");
/(z)?a/.test("a");
assert(R.$1, "");
assert(R.lastParen, "");

if (typeof Intl !== "undefined" && Intl.NumberFormat) {
    new Intl.NumberFormat("de-DE-u-nu-latn", {
        get style() {
            /(callback)/.test("callback");
            return "decimal";
        }
    });
    assert(R.$1, "callback");
}
