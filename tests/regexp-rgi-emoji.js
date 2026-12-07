import { assert, assertThrows } from "./assert.js";

const person = "\u{1F44D}";
const modifier = "\u{1F3FD}";
const emoji = person + modifier;
const flag = "\u{1F1E8}\u{1F1F6}";

assert(/\p{RGI_Emoji}/v.exec(emoji)[0], emoji);
assert(/(?<emoji>\p{RGI_Emoji})\u{1F3FD}/v.exec(emoji).groups.emoji, person);
assert(/(?<=\p{RGI_Emoji})a/v.exec(flag + "a").index, flag.length);
assert(flag.replace(/\p{RGI_Emoji}/gv, "x"), "x");
assert(/\p{RGI_Emoji}/v.test("\u{1F1E8}"), false);
assertThrows(SyntaxError, () => new RegExp("\\p{RGI_Emoji}", "u"));
assertThrows(SyntaxError, () => new RegExp("\\P{RGI_Emoji}", "v"));

// Subtraction compares whole elements. Match longer alternatives first, but
// allow backtracking to a shorter one when the following atom requires it.
assert(/[\q{abc|ab|a}--b]c/v.exec("abc")[0], "abc");
assert(/(?<=[\q{abc|xy}--\q{ab}])z/v.exec("xyz").index, 2);
assert(/^[\q{|ab}--a]+$/v.test(""), true);
assert(/^[\q{ab|}--\q{}]$/v.test(""), false);
assert(/^[\q{aB|Cd}--\q{AB}]$/iv.test("ab"), false);
assert(/^[\q{aB|Cd}--\q{AB}]$/iv.test("cD"), true);
assert(/[[a-z]--[A-F]--[x-z]]/iv.exec("Fg")[0], "g");
assertThrows(SyntaxError, () => new RegExp("[a-z--b]", "v"));
assertThrows(SyntaxError, () => new RegExp("[a--b&&c]", "v"));
assertThrows(SyntaxError, () => new RegExp("[a&&&]", "v"));
assertThrows(SyntaxError, () => new RegExp("[^\\q{xy}--\\q{xy}]", "v"));

// Flag sequences are an exact subset of RGI, including inside set operations.
assert(/^[\p{RGI_Emoji}--\p{RGI_Emoji_Flag_Sequence}]$/v.test(flag), false);
assert(/^[\p{RGI_Emoji}--\p{RGI_Emoji_Flag_Sequence}]$/v.test(emoji), true);
assert(/^[\p{RGI_Emoji_Flag_Sequence}&&\q{\u{1F1E8}\u{1F1F6}|ab}]$/v.test(flag), true);
assert(/^\p{RGI_Emoji_Flag_Sequence}$/v.test("\u{1F1FF}\u{1F1FF}"), false);
assert(/(?<=\p{RGI_Emoji_Modifier_Sequence})x/v.test(emoji + "x"), true);
assertThrows(SyntaxError, () => new RegExp("[^\\p{Basic_Emoji}]", "v"));

assert(/[\p{RGI_Emoji}&&\p{RGI_Emoji_Flag_Sequence}]/v.exec(flag)[0], flag);
assert(/^[\p{ASCII}&&\p{Letter}]$/v.test("&"), false);
assert(/^(?i:[\q{Cat|dog}--\q{DOG}])$/v.test("cAT"), true);
assert(/^(?i:[\q{Cat|dog}--\q{DOG}])$/v.test("dog"), false);
assert(/(?<=([\q{b|ab}]))c/v.exec("abc")[1], "ab");
