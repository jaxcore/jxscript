# Suggested Test262 revisions for Annex B and private elements

An unrestricted JXScript desktop run of Test262 at `a6f387de323eb9ae56448bdb71c5d315df631ce4` produced four failing files. We suggest revising the post-block assertions in one Annex B file. The other three files exercise a proposed change to private elements and already carry its feature tag. We suggest retaining their proposal coverage and clarifying its scope. [Pinned Test262 revision](https://github.com/tc39/test262/tree/a6f387de323eb9ae56448bdb71c5d315df631ce4) · [Run results](../compatibility/reports/test262-desktop-overview.md)

## 1. Annex B block function named `arguments`

The file covers three non-strict functions with different parameter lists: empty, one parameter named `x`, and a rest parameter. Each expects the original arguments object both before and after a block containing `function arguments() {}`. The in-block assertions also verify that the block function is callable before its declaration is evaluated. [Pinned test](https://github.com/tc39/test262/blob/a6f387de323eb9ae56448bdb71c5d315df631ce4/test/annexB/language/function-code/block-decl-func-skip-arguments.js)

The current algorithm checks the names of explicit parameters for a conflict. All three parameter lists pass that check. The special case for the name `arguments` skips creating a new outer binding. Evaluating the block declaration still assigns the block function to the existing binding. Two staging tests already expect this result. [FunctionDeclarationInstantiation](https://tc39.es/ecma262/multipage/ordinary-and-exotic-objects-behaviours.html#sec-functiondeclarationinstantiation) · [Related pinned tests](annex-b-arguments.md)

**Suggested change.** Keep the before-block and in-block checks in each variant. Capture the block function and assert its identity after the block, as below. Refresh the algorithm excerpt in the frontmatter. A separate control with an explicit parameter named `arguments` could verify that the outer parameter retains its supplied value.

```js
// Run as a non-strict script with Annex B block-function semantics.
(function () {
  var blockFunction;
  assert.sameValue(Object.prototype.toString.call(arguments), "[object Arguments]");
  {
    blockFunction = arguments;
    function arguments() {}
  }
  assert.sameValue(arguments, blockFunction);
}());
```

## 2–4. Private elements on non-extensible ordinary objects

All three files declare `features: [nonextensible-applies-to-private]` among their metadata. The proposal makes installing a new private element on a non-extensible object throw. The current ECMA-262 algorithms allow a fresh private element on an ordinary object, even after freezing. A duplicate private name still throws. The browser host hook only permits additional restrictions for host-defined exotic objects. [Test262 feature registry](https://github.com/tc39/test262/blob/main/features.txt) · [TC39 proposal](https://github.com/tc39/proposal-nonextensible-applies-to-private) · [PrivateFieldAdd](https://tc39.es/ecma262/multipage/abstract-operations.html#sec-privatefieldadd) · [PrivateMethodOrAccessorAdd](https://tc39.es/ecma262/multipage/abstract-operations.html#sec-privatemethodoraccessoradd) · [HostEnsureCanAddPrivateElement](https://tc39.es/ecma262/multipage/abstract-operations.html#sec-hostensurecanaddprivateelement)

| Pinned file | Expectation under review | Suggested revision |
| --- | --- | --- |
| [2. Non-extensible class instances and constructors](https://github.com/tc39/test262/blob/a6f387de323eb9ae56448bdb71c5d315df631ce4/test/language/statements/class/elements/private-class-field-on-nonextensible-objects.js) | A base constructor prevents extensions before a derived field, method, or accessor is installed. Two further cases prevent extensions inside an instance or static field initializer. Each expects a throw. | Keep the assertions and tag. Identify the proposal in the description and cite its algorithm in the frontmatter, which currently attributes the extensibility check to field definition without qualification. |
| [3. Non-extensible object returned by a base constructor](https://github.com/tc39/test262/blob/a6f387de323eb9ae56448bdb71c5d315df631ce4/test/language/statements/class/subclass/private-class-field-on-nonextensible-return-override.js) | A base constructor returns a caller-supplied ordinary object. Derived field, method, and accessor installation each expect a throw if that object is non-extensible. | Keep this distinct return-override coverage and its feature tag. Clarify the proposal citation as in file 2. |
| [4. SpiderMonkey staging test for sealed and frozen objects](https://github.com/tc39/test262/blob/a6f387de323eb9ae56448bdb71c5d315df631ce4/test/staging/sm/PrivateName/modify-non-extensible.js) | The failing assertion expects the first installation on an already frozen plain object to throw. Earlier assertions update private fields installed before sealing or freezing. | Consider moving the frozen-before-installation assertion to a small proposal-tagged test. The existing-field updates and proxy checks can then run independently. Replace the staging file’s pending description with the behavior it covers. |

This minimal return-override example illustrates the distinction. Current ECMA-262 reaches the final assertion. An implementation of the tagged proposal throws at construction.

```js
class Base { constructor(receiver) { return receiver; } }
class Derived extends Base {
  #value = 42;
  static read(receiver) { return receiver.#value; }
}
const receiver = Object.freeze({});
assert.sameValue(new Derived(receiver), receiver);
assert.sameValue(Derived.read(receiver), 42);
```

For implementers reporting results, the feature tag provides the selection criterion. A survey that deliberately enables every tag can publish its raw failures and identify these three as proposal coverage. A run targeting the published language can filter on the tag.
