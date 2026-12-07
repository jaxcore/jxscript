/*---
description: Keyed Promise combinators preserve property order, receiver semantics and settlement behavior
features: [await-dictionary]
flags: [module]
---*/
import { assert, assertThrows } from "./assert.js";

async function rejectedWith(promise, expected) {
    try {
        await promise;
    } catch (error) {
        assert(error, expected);
        return;
    }
    throw Error("expected rejection");
}

const marker = {};
for (const method of ["allKeyed", "allSettledKeyed"]) {
    class Child extends Promise {}
    const empty = Child[method]({});
    assert(empty instanceof Child, true);
    assert(Object.getPrototypeOf(await empty), null);
    assertThrows(TypeError, () => Promise[method].call(undefined, {}));
    for (const primitive of [null, undefined, 1, "abc"]) {
        const error = await Child[method](primitive).then(() => null, e => e);
        assert(error instanceof TypeError, true);
    }
    class Broken extends Promise { static get resolve() { throw marker; } }
    await rejectedWith(Broken[method](null), marker);
    await rejectedWith(Child[method]({get x() { throw marker; }}), marker);

    const symbol = Symbol("key");
    let release;
    const input = Object.create({ inherited: 0 });
    input.first = new Promise(r => { release = r; });
    Object.defineProperty(input, "hidden", { get() { throw Error("hidden"); } });
    Object.defineProperty(input, "__proto__", { value: 2, enumerable: true });
    input[symbol] = 3;
    const pending = Child[method](input);
    release(1);
    const result = await pending;
    assert(Object.getPrototypeOf(result), null);
    const keys = Reflect.ownKeys(result);
    assert(keys.length, 3);
    assert(keys[0], "first");
    assert(keys[1], "__proto__");
    assert(keys[2], symbol);
    for (let i = 0; i < keys.length; ++i) {
        const record = result[keys[i]];
        if (method === "allKeyed") assert(record, i + 1);
        else {
            assert(record.status, "fulfilled");
            assert(record.value, i + 1);
            assert(Object.getPrototypeOf(record), Object.prototype);
        }
    }

    const trace = [];
    class Traced extends Promise {
        static get resolve() {
            trace.push("resolve getter");
            return function (x) {
                assert(this, Traced);
                trace.push("resolve " + x);
                return Promise.resolve(x);
            };
        }
    }
    const target = {get a() { delete this.b; return 1; }, b: 2};
    const proxy = new Proxy(target, {
        ownKeys(t) { trace.push("keys"); return Reflect.ownKeys(t); },
        getOwnPropertyDescriptor(t, k) { trace.push("desc " + k); return Reflect.getOwnPropertyDescriptor(t, k); },
        get(t, k) { trace.push("get " + k); return Reflect.get(t, k); }
    });
    assert(Object.keys(await Traced[method](proxy)).join(), "a");
    assert(trace.join(), "resolve getter,keys,desc a,get a,resolve 1,desc b");
}

await rejectedWith(Promise.allKeyed({bad: Promise.reject(marker)}), marker);
const mixed = await Promise.allSettledKeyed({ok: 1, bad: Promise.reject(marker)});
assert(mixed.bad.status, "rejected");
assert(mixed.bad.reason, marker);
assert("value" in mixed.bad, false);

class Direct extends Promise { static resolve(x) { return x; } }
let finish;
const pending = Direct.allSettledKeyed({
    a: { then(ok, fail) { ok(1); fail(2); ok(3); } },
    b: { then(ok, fail) { finish = () => { fail(marker); ok(4); }; } }
});
let settled = false;
pending.then(() => { settled = true; });
await Promise.resolve();
assert(settled, false);
finish();
const guarded = await pending;
assert(guarded.a.value, 1);
assert(guarded.b.reason, marker);

// For a custom capability, the final asynchronous handler returns the resolver's value.
let receiver, resolveLast;
function Capability(executor) {
    executor(value => { receiver = value; return 17; }, () => {});
}
Capability.resolve = x => x;
Promise.allKeyed.call(Capability, {a: {then(ok) { resolveLast = ok; }}});
assert(resolveLast(9), 17);
assert(receiver.a, 9);
assert(resolveLast(10), undefined);
assert(receiver.a, 9);
