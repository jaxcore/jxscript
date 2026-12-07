import { assert, assertThrows } from "./assert.js";

function call(o) { return o.total(); }
function capture(o) { return () => o.total(); }
const p = { x: 17, y: 25, total() { return this.x + this.y; } };
const run = capture(p);
assert(call(p), 42);
assert(Function("o", "return o.total();")(p), 42);
assert(run(), 42);
p.x = p.y = 2147483647;
assert(run(), 4294967294);
p.total = function () { return this.z + this.x; };
p.z = -10;
assert(run(), 2147483637);
p.z = "abc";
assert(run(), "abc2147483647");

let calls = 0;
const original = p.total;
Object.defineProperty(p, "total", { configurable: true, get() { calls++; return original; } });
assert(run(), "abc2147483647");
assert(calls, 1);
delete p.total;
Object.setPrototypeOf(p, { total() { return this; } });
assert(run() === p);
p.total = original.bind({z: 3, x: 4});
assert(run(), 7);
p.total = new Proxy(original, {apply(fn, receiver) { calls++; return receiver; }});
assert(run() === p);
assert(calls, 2);
p.total = original;
let order = "";
const proxy = new Proxy(p, {get(t, k) { order += k; return t[k]; }});
assert(call(proxy), "abc2147483647");
assert(order, "totalzx");
Object.defineProperty(p, "z", {get() { calls++; throw sentinel; }});
const sentinel = {};
try {
    run();
    throw Error("expected getter to throw");
} catch (e) {
    assert(e === sentinel);
}
assert(calls, 3);
p.total = 7;
assertThrows(TypeError, run);
assertThrows(TypeError, () => call(null));
