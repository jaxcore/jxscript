function frame(stack) {
    return stack.trimStart().split("\n")[0].trim().split(" (")[0];
}
function check(actual, expected) {
    if (actual !== expected)
        throw Error("Expected " + expected + ", received " + actual);
}

class Board {
    render() { return new Error().stack; }
    static start() { return new Error().stack; }
    get status() { return new Error().stack; }
}
class Puzzle extends Board {}
const borrowed = Puzzle.prototype.render;
check(frame(borrowed.call({})), "at Board.render");
check(frame(Puzzle.start()), "at Board.start");
check(frame(new Puzzle().status), "at Board.get status");
check(borrowed.name, "render");

const literal = { render() { return new Error().stack; } };
check(frame(literal.render()), "at render");
Object.defineProperty(Board.prototype, "constructor", {
    get() { throw Error("Stack formatting invoked a getter"); }
});
check(frame(borrowed()), "at render");
