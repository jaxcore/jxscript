// Portable clone profile for primitives, arrays and ordinary object graphs.
({
    structuredClone(input, options = undefined) {
        if (!arguments.length) throw new TypeError("structuredClone requires a value")
        const transfer = options?.transfer
        if (transfer !== undefined) {
            for (const item of transfer)
                throw new DOMException("Transfers are unsupported", "DataCloneError")
        }

        const seen = new Map()
        const pending = []
        function copy(value) {
            const type = typeof value
            if (type === "function" || type === "symbol")
                throw new DOMException("Cannot clone " + type, "DataCloneError")
            if (value === null || type !== "object") return value
            if (seen.has(value)) return seen.get(value)

            const array = Array.isArray(value)
            const proto = Object.getPrototypeOf(value)
            if (value === globalThis || (!array && proto !== Object.prototype && proto !== null))
                throw new DOMException("Expected an array or plain object", "DataCloneError")
            const result = array ? new Array(value.length) : {}
            seen.set(value, result)
            pending.push({value, result, keys: Object.keys(value), index: 0})
            return result
        }

        const result = copy(input)
        // Walk depth-first without consuming the embedded JS stack for nested data.
        while (pending.length) {
            const frame = pending[pending.length - 1]
            if (frame.index === frame.keys.length) {
                pending.pop()
                continue
            }
            const key = frame.keys[frame.index++]
            if (Object.hasOwn(frame.value, key))
                Object.defineProperty(frame.result, key, {
                    value: copy(frame.value[key]), enumerable: true, writable: true, configurable: true
                })
        }
        return result
    }
}).structuredClone
