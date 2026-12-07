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
