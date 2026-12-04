import { assert, assertThrows } from "./assert.js";

const env = { x: 1 };
const strictWrite = Function("env", `
    with (env) {
        return function (rhs) {
            "use strict";
            x = rhs();
        };
    }
`)(env);

assertThrows(ReferenceError, () => strictWrite(() => {
    delete env.x;
    return 2;
}));
assert(!Object.hasOwn(env, "x"));

env.x = 1;
const suspended = Function("env", `
    return function* () {
        with (env) { x = yield 1; }
    }();
`)(env);
assert(suspended.next().value, 1);
env[Symbol.unscopables] = { x: true };
assert(suspended.next(3).done);
assert(env.x, 3);

delete env[Symbol.unscopables];
env.method = function () { return this; };
const evaluate = Function("env", "rhs", `
    with (env) {
        eval("x = rhs()");
        return eval("method()");
    }
`);
assert(evaluate(env, () => {
    env[Symbol.unscopables] = { x: true };
    return 4;
}) === env);
assert(env.x, 4);

const missing = {
    x: 1,
    get [Symbol.unscopables]() {
        delete this.x;
        return null;
    },
};
assert(Function("env", "let x = 2; with (env) { return x; }")(missing), undefined);
assertThrows(SyntaxError, () => Function('"use strict"; with ({}) {}'));

const typed = new Int32Array(1);
const inheritor = Object.create(typed);
assert(Reflect.set(inheritor, "NaN", 1));
assert(!Object.hasOwn(inheritor, "NaN"));
assert(Reflect.set(typed, "NaN", 1));
assert(!Object.hasOwn(typed, "NaN"));
assert(Reflect.set(typed, "-NaN", 1));
assert(typed["-NaN"], 1);
