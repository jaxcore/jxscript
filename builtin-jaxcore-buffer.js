// Loaded on first access to globalThis.Buffer. Storage is the engine's Uint8Array.
;(function (parse, format) {
    function size(n) {
        if (typeof n !== "number") throw new TypeError("expected a byte length")
        if (!(n >= 0 && n <= 0x7fffffff)) throw new RangeError("invalid byte length")
        return Math.trunc(n)
    }
    function encoding(name) {
        switch (name?.toLowerCase() || "utf8") {
        case "utf8": case "utf-8": return "utf8"
        case "binary": case "latin1": return "latin1"
        case "base64": return "base64"
        case "hex": return "hex"
        default: throw new TypeError("unknown Buffer encoding")
        }
    }
    return class Buffer extends Uint8Array {
        static alloc(length, fill = 0) {
            const result = new Buffer(size(length))
            if (typeof fill !== "number") throw new TypeError("expected a numeric fill byte")
            if (fill) result.fill(fill)
            return result
        }
        static from(value, encOrOffset, length) {
            if (typeof value === "string") {
                const mode = encoding(encOrOffset)
                return new Buffer(parse(mode === "utf8" ? value.toWellFormed() : value, mode, false))
            }
            if (value instanceof ArrayBuffer) return new Buffer(value, encOrOffset, length)
            if (Array.isArray(value) || ArrayBuffer.isView(value)) return new Buffer(value)
            throw new TypeError("expected a string, array, typed array or ArrayBuffer")
        }
        static isBuffer(value) { return value instanceof Buffer }
        static byteLength(value, enc) {
            if (ArrayBuffer.isView(value) || value instanceof ArrayBuffer) return value.byteLength
            if (typeof value !== "string") throw new TypeError("expected a string or buffer")
            const mode = encoding(enc)
            if (mode === "hex") return Math.floor(value.length / 2)
            if (mode === "base64") return Math.floor(value.replace(/={1,2}$/, "").length * 3 / 4)
            return parse(mode === "utf8" ? value.toWellFormed() : value, mode, true)
        }
        static concat(list, length) {
            if (!Array.isArray(list)) throw new TypeError("expected an array")
            let total = 0
            for (const bytes of list) {
                if (!(bytes instanceof Uint8Array)) throw new TypeError("expected Uint8Array")
                total += bytes.length
            }
            const result = Buffer.alloc(length === undefined ? total : length)
            let pos = 0
            for (const bytes of list) {
                const count = Math.min(bytes.length, result.length-pos)
                if (!count) continue
                result.set(bytes.subarray(0, count), pos)
                pos += count
            }
            return result
        }
        slice(start, end) { return this.subarray(start, end) }
        toString(enc, start = 0, end = this.length) {
            return format(this.subarray(Math.max(0, start), Math.max(0, end)), encoding(enc))
        }
    }
})
