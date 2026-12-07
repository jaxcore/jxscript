import { assert, assertThrows } from "./assert.js";

const encoder = new TextEncoder();
assert(encoder.encoding, "utf-8");
assert(encoder.encode("A😀\ud800").join(), "65,240,159,152,128,239,191,189");
const destination = new Uint8Array(4);
let progress = encoder.encodeInto("😀!", destination.subarray(1));
assert(progress.read, 0);
assert(progress.written, 0);
progress = encoder.encodeInto("😀!", destination);
assert(progress.read, 2);
assert(progress.written, 4);
assert(destination.join(), "240,159,152,128");
assertThrows(TypeError, () => encoder.encodeInto("x", new Int8Array(4)));

const object = {count: 2n};
const graph = [object, , object];
graph.push(graph);
const copy = structuredClone(graph);
assert(copy !== graph);
assert(copy[0] !== object);
assert(copy[0].count, 2n);
assert(copy[0] === copy[2]);
assert(copy[3] === copy);
assert(!(1 in copy));
assertThrows(TypeError, () => structuredClone());
assertThrows(TypeError, () => new structuredClone({}));
for (const operation of [() => structuredClone(Symbol()), () => structuredClone(1, {transfer: [new ArrayBuffer(1)]})]) {
    let error;
    try { operation(); } catch (e) { error = e; }
    assert(error?.name, "DataCloneError");
}
