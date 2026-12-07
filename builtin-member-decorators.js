// The operation numbers match MemberDecoratorOp in quickjs.c.
;(function (call, descriptor, define, TypeError) {
    "use strict";
    const records = { __proto__: null }, kinds = ["method", "getter", "setter", "accessor", "field"];
    let count = 0;
    function callable(fn) {
        if (typeof fn !== "function") throw new TypeError("expected decorator function");
        return fn;
    }
    function callbacks(list, receiver) {
        for (let i = 0; i < list.length; i++) call(receiver, list[i]);
    }
    function decorate(r) {
        const { kind, key, target, original, list } = r;
        const extras = r.extras, transforms = r.transforms;
        let get = original && original.get, set = original && original.set;
        let value = kind === 0 ? original.value : kind === 1 ? get : kind === 2 ? set : undefined;
        for (let i = list.length - 1; i >= 3; i -= 2) {
            let open = true;
            const access = { has(obj) { return key in obj; } };
            if (kind !== 2) define(access, "get", {__proto__: null, value: obj => obj[key], configurable: true, writable: true, enumerable: true});
            if (kind >= 2) define(access, "set", {__proto__: null, value: (obj, v) => { obj[key] = v; }, configurable: true, writable: true, enumerable: true});
            const context = {
                kind: kinds[kind], name: key, static: r.static, private: false, access,
                addInitializer(fn) {
                    if (!open) throw new TypeError("decorator has already returned");
                    callable(fn);
                    extras[extras.length++] = fn;
                }
            };
            let result;
            try {
                result = call(list[i-1], list[i], kind === 3 ? { get, set } : value, context);
            } finally { open = false; }
            if (result === undefined) continue;
            if (kind === 3) {
                if (result === null || (typeof result !== "object" && typeof result !== "function"))
                    throw new TypeError("expected accessor decorator object");
                const g = result.get;
                if (g !== undefined) get = callable(g);
                const s = result.set;
                if (s !== undefined) set = callable(s);
                const init = result.init;
                if (init !== undefined) transforms[transforms.length++] = callable(init);
            } else if (kind === 4) {
                transforms[transforms.length++] = callable(result);
            } else {
                value = callable(result);
            }
        }
        if (kind === 4) return;
        // A later class element may have overwritten one or both halves.
        const current = descriptor(target, key);
        if (!current) return;
        if (kind === 0 && current.value === original.value)
            define(target, key, {__proto__: null, value});
        if ((kind === 1 || kind === 3) && current.get === original.get)
            define(target, key, {__proto__: null, get: kind === 1 ? value : get});
        if ((kind === 2 || kind === 3) && current.set === original.set)
            define(target, key, {__proto__: null, set: kind === 2 ? value : set});
    }
    return function member(value, op, key, arg) {
        if (op < 10) {
            const kind = op % 5;
            if (typeof key === "number") key = "" + key;
            records[count++] = {
                kind, key, static: op >= 5, target: value, list: arg,
                original: kind === 4 ? undefined : descriptor(value, key),
                extras: {__proto__: null, length: 0}, transforms: {__proto__: null, length: 0}
            };
        } else if (op === 10) {
            // Static non-fields, instance non-fields, static fields, instance fields.
            for (let group = 0; group < 4; group++)
                for (let i = 0; i < count; i++) {
                    const r = records[i];
                    if ((r.kind === 4 ? 2 : 0) + (r.static ? 0 : 1) === group) {
                        decorate(r);
                        r.target = r.original = r.list = undefined;
                    }
                }
        } else if (op === 11 || op === 12) {
            for (let i = 0; i < count; i++) {
                const r = records[i];
                if (r.kind < 3 && r.static === (op === 12)) callbacks(r.extras, value);
            }
        } else if (op === 13) {
            const transforms = records[key].transforms;
            for (let i = transforms.length; i-- > 0;) value = call(arg, transforms[i], value);
            return value;
        } else {
            callbacks(records[key].extras, value);
        }
    };
})
