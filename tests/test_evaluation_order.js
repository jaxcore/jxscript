import { assert, assertArrayEquals, assertThrows } from "./assert.js";

const log = [];
const key = {
    [Symbol.toPrimitive]() {
        log.push("key");
        return "prop";
    },
};

function rhs() {
    log.push("rhs");
    return 2;
}

for (const base of [null, undefined]) {
    assertThrows(TypeError, () => { base[(log.push("key expression"), key)] = rhs(); });
    assertArrayEquals(log, ["key expression", "rhs"]);
    log.length = 0;
}

const target = {
    get prop() {
        log.push("get");
        return 1;
    },
    set prop(value) {
        log.push(value);
    },
};

target[key] += rhs();
assertArrayEquals(log, ["key", "get", "rhs", 3]);
log.length = 0;

const object = { [key]: function () {} };
assert(object.prop.name, "prop");
assertArrayEquals(log, ["key"]);
log.length = 0;

const badKey = {
    [Symbol.toPrimitive]() {
        log.push("key");
        throw new RangeError();
    },
};

const iterable = {
    [Symbol.iterator]() {
        return this;
    },
    next() {
        log.push("next");
        return { done: false, value: 1 };
    },
    return() {
        log.push("close");
        return {};
    },
};

assertThrows(RangeError, () => { [target[badKey]] = iterable; });
assertArrayEquals(log, ["next", "key", "close"]);

log.length = 0;
const readonly = 1;
assertThrows(TypeError, () => { readonly = rhs(); });
assertThrows(TypeError, () => { readonly += rhs(); });
assertArrayEquals(log, ["rhs", "rhs"]);

log.length = 0;
assertThrows(ReferenceError, () => {
    uninitialized = rhs();
    let uninitialized;
});
assertArrayEquals(log, ["rhs"]);

log.length = 0;
assertThrows(ReferenceError, () => {
    uninitialized += rhs();
    let uninitialized;
});
assertArrayEquals(log, []);
