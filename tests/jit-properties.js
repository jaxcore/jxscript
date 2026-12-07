import { assert, assertThrows } from "./assert.js";

function read(o) { return o.x; }
function pair(o) { return o.x + o.y; }
function capture(point) { return () => point.x + point.y; }

const p = {x: 17, y: 25};
const f = capture(p);
assert(read(p), 17);
assert(pair(p), 42);
assert(f(), 42);
p.x = -7;
assert(f(), 18);
assert(read({other: 1, x: -9}), -9);
assert(capture({y: 100, x: 2})(), 102);
p.x = p.y = 2147483647;
assert(f(), 4294967294);
p.x = p.y = -2147483648;
assert(f(), -4294967296);
delete p.x;
Object.setPrototypeOf(p, {x: 4});
assert(read(p), 4);
p.x = "a";
p.y = 3;
assert(f(), "a3");
let order = "";
Object.defineProperty(p, "y", { get() { order += "y"; return 5; } });
p.x = { valueOf() { order += "v"; return 2; } };
assert(f(), 7);
assert(order, "yv");

function checkReassignment() {
    let q = {x: 2, y: 3};
    const changing = () => q.x + q.y;
    assert(changing(), 5);
    Object.defineProperty(q, "x", { get() { q = {y: 8}; return 7; } });
    assert(changing(), 15);
}
checkReassignment();
let seen = "";
assert(pair(new Proxy({x: 2, y: 5}, {get(t,k) { seen += k; return t[k]; }})), 7);
assert(seen, "xy");
assert(read({}), undefined);
assertThrows(TypeError, () => read(null));
const marker = {};
assert(read({x: marker}) === marker);
const throwing = {get x() { throw marker; }, get y() { throw Error("unexpected read"); }};
try {
    pair(throwing);
    throw Error("expected getter to throw");
} catch (error) {
    assert(error === marker);
}
function checkUninitialized() {
    const early = () => point.x;
    assertThrows(ReferenceError, early);
    const point = {x: 9};
    assert(early(), 9);
}
checkUninitialized();
