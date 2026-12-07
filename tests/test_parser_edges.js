import { assert, assertArrayEquals, assertThrows } from "./assert.js";

class Accessors {
    get /*
    */
    *values() { yield 1; }

    set
    value(v) { this.current = v; }
}

const accessors = new Accessors();
assert(Object.hasOwn(accessors, "get"));
assertArrayEquals([...accessors.values()], [1]);
accessors.value = 2;
assert(accessors.current, 2);
assertThrows(SyntaxError, () => Function("class C { get *values() {} }"));

class Brand {
    #field;

    check() {
        return #field in this in { true: 1 };
    }
}

assert(new Brand().check());
assertThrows(SyntaxError, () => Function("return 1 + [] = [];"));
assertArrayEquals(Function("let x; return ([x] = [1], [x]);")(), [1]);

const log = [];
const receiver = {
    method(value) {
        assert(this, receiver);
        log.push(value);
    },
};

const assign = Function("receiver", "rhs", "(receiver.method(...[42])) = rhs();");
assertThrows(ReferenceError, () => assign(receiver, () => log.push("rhs")));
assertArrayEquals(log, [42]);

Function("f", "for (f() of []) {}")(() => { throw new Error("Unexpected call"); });

for (const source of [
    '"use strict"; f() = 1;',
    "f() ||= 1;",
    "f?.() = 1;",
    "new f() = 1;",
    "f`tag` = 1;",
    "[f()] = [];",
    "f() = ;",
]) {
    assertThrows(SyntaxError, () => Function("f", source));
}
