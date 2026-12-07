export let count = await Promise.resolve(0);
export function increment() { return ++count; }
export const empty = undefined;
export const object = {};

// An import of a named export must not assimilate the namespace as a thenable.
export function then() { throw Error("unexpected namespace assimilation"); }
