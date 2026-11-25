function check(value, expectedType) {
    try {
        value();
    } catch (error) {
        if (error instanceof TypeError && error.message === expectedType + " is not a function")
            return;
        throw error;
    }
    throw Error("Expected a TypeError");
}

check(17, "number");
check(null, "null");
check(undefined, "undefined");
check({[Symbol.toPrimitive]() { throw Error("Unexpected conversion"); }}, "object");
