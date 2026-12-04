import { assert } from "./assert.js";

const depth = 100_000;

function narrow(n, sum) {
    if (n === 0) return sum;
    return wide(n - 1, sum, 1, 2, 3, 4, 5, 6);
}

function wide(n, sum, a, b, c, d, e, f) {
    const total = a + b + c + d + e + f;
    return n === 0 ? sum + total : narrow(n - 1, sum + total);
}

assert(narrow(depth, 0), 1_050_000);

const receiver = {
    sum(n, total = 0) {
        if (n === 0) return total;
        return this.sum(...[n - 1, total + n]);
    },
};
assert(receiver.sum(depth), 5_000_050_000);

function forward(n) {
    if (n === 0) return this.value;
    return step(n - 1);
}
const step = new Proxy(forward, {}).bind({value: 42});
assert(step(depth), 42);

function indirect(n) {
    if (n === 0) return this.value;
    if (n % 3 === 0) return indirect.call(this, n - 1);
    if (n % 3 === 1) return indirect.apply(this, [n - 1]);
    return Reflect.apply(indirect, this, [n - 1]);
}
assert(indirect.call({value: 23}, depth), 23);

function deliverAcrossFrames(n, first, last) {
    let value = n;
    const read = () => value;
    if (n === 0) return [first(), last(), read()];
    return deliverAcrossFrames(n - 1, first ?? read, read);
}
const reads = deliverAcrossFrames(depth);
assert(reads[0], depth);
assert(reads[1], 1);
assert(reads[2], 0);

function throwValue() {
    throw 42;
}

function protectedCall() {
    try {
        return throwValue();
    } catch (err) {
        return err;
    }
}
assert(protectedCall(), 42);

let finallyRan = false;
function withFinally() {
    try {
        return protectedCall();
    } finally {
        finallyRan = true;
    }
}
assert(withFinally(), 42);
assert(finallyRan);

function directEval() {
    const local = 42;
    return eval("local");
}
assert(directEval(), 42);
