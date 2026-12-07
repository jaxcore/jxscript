// Factory called once per realm, with private locale and Unicode services.
(function (supported, lookup, createInstance, boundaries) {
    "use strict";
    const segmenters = new WeakMap(), collections = new WeakMap(), cursors = new WeakMap();
    const granularities = ["grapheme", "word", "sentence"];
    function slots(map, receiver) {
        const state = map.get(receiver);
        if (!state) throw new TypeError("Incompatible segmenter receiver");
        return state;
    }
    function endOffsets(state) {
        return state.ends ??= boundaries(state.input, state.mode);
    }
    function segmentAt(state, index) {
        const ends = endOffsets(state);
        const start = index ? ends[index - 1] : 0;
        const segment = state.input.slice(start, ends[index]);
        const result = {segment, index:start, input:state.input};
        if (state.mode === 1)
            result.isWordLike = /[\p{Letter}\p{Number}]/u.test(segment);
        return result;
    }

    class SegmentIterator {
        next() {
            const cursor = slots(cursors, this);
            if (cursor.index === endOffsets(cursor.state).length)
                return {value:undefined, done:true};
            return {value:segmentAt(cursor.state, cursor.index++), done:false};
        }
    }
    Object.setPrototypeOf(SegmentIterator.prototype,
        Object.getPrototypeOf(Object.getPrototypeOf([][Symbol.iterator]())));
    delete SegmentIterator.prototype.constructor;
    Object.defineProperty(SegmentIterator.prototype, Symbol.toStringTag,
        {value:"Segmenter String Iterator", configurable:true});

    class Segments {
        containing(index) {
            const state = slots(collections, this);
            const offset = Math.trunc(+index) || 0;
            if (offset < 0 || offset >= state.input.length) return;
            const ends = endOffsets(state);
            let low = 0, high = ends.length;
            while (low < high) {
                const mid = low + Math.floor((high - low) / 2);
                if (ends[mid] <= offset) low = mid + 1;
                else high = mid;
            }
            return segmentAt(state, low);
        }
        [Symbol.iterator]() {
            const state = slots(collections, this);
            const iterator = Object.create(SegmentIterator.prototype);
            cursors.set(iterator, {state, index:0});
            return iterator;
        }
    }
    delete Segments.prototype.constructor;

    class Segmenter {
        static supportedLocalesOf(locales) { return supported(locales, arguments[1]); }
        resolvedOptions() {
            const {locale, granularity} = slots(segmenters, this);
            return {locale, granularity};
        }
        segment(string) {
            const {granularity} = slots(segmenters, this);
            const input = `${string}`;
            const segments = Object.create(Segments.prototype);
            collections.set(segments, {input, mode:granularities.indexOf(granularity), ends:undefined});
            return segments;
        }
    }
    const ctor = new Proxy(Segmenter, {
        construct(target, args, newTarget) {
            const instance = createInstance(newTarget, 6);
            const [locales, options] = args;
            const matches = supported(locales);
            if (options !== undefined && (options === null ||
                (typeof options !== "object" && typeof options !== "function")))
                throw new TypeError("Invalid Segmenter options");
            const matcher = options?.localeMatcher;
            if (matcher !== undefined && !["lookup","best fit"].includes(`${matcher}`))
                throw new RangeError("Invalid localeMatcher");
            const tag = matches[0]?.split(/-[a-z0-9]-/i, 1)[0];
            const base = lookup(tag);
            const locale = base === "en" && /^en-US(?:-|$)/.test(tag) ? "en-US" : base;
            const requested = options?.granularity;
            const granularity = requested === undefined ? "grapheme" : `${requested}`;
            if (!granularities.includes(granularity)) throw new RangeError("Invalid granularity");
            segmenters.set(instance, {locale, granularity});
            return instance;
        }
    });
    Object.defineProperty(Segmenter.prototype, "constructor", {value:ctor});
    Object.defineProperty(Segmenter.prototype, Symbol.toStringTag, {value:"Intl.Segmenter", configurable:true});
    return ctor;
})
