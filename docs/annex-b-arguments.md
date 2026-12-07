# Annex B block functions named `arguments`

In a non-strict script, a function has an implicit `arguments` object. A block inside it can also declare a function named `arguments`. The pinned tests disagree about which value the enclosing function sees **after the block runs**.

```js
(function () {
    const before = typeof arguments;
    { function arguments() {} }
    return [before, typeof arguments];
})();
```

JXScript returns `["object", "function"]`. Under the ECMAScript Annex B rules that JXScript implements, an explicit parameter named `arguments` would prevent the legacy assignment. In this example there are no parameters. The declaration therefore assigns the block’s function to the existing `arguments` binding. [ECMAScript FunctionDeclarationInstantiation](https://tc39.es/ecma262/multipage/ordinary-and-exotic-objects-behaviours.html#sec-functiondeclarationinstantiation)

| Pinned Test262 case | Expected value after the block | JXScript result |
| --- | --- | --- |
| [Annex B block declaration](https://github.com/tc39/test262/blob/a6f387de323eb9ae56448bdb71c5d315df631ce4/test/annexB/language/function-code/block-decl-func-skip-arguments.js) | Original arguments object | Fail |
| [SpiderMonkey block declaration](https://github.com/tc39/test262/blob/a6f387de323eb9ae56448bdb71c5d315df631ce4/test/staging/sm/lexical-environment/block-scoped-functions-annex-b-arguments.js) | Block function | Pass |
| [SpiderMonkey case with direct eval](https://github.com/tc39/test262/blob/a6f387de323eb9ae56448bdb71c5d315df631ce4/test/staging/sm/regress/regress-602621.js) | Block function | Pass |

The first two tests already conflict without `eval`. Both can run in one configuration, but one consistent binding rule cannot satisfy both expectations. All JXScript builds follow the specification here. The older Annex B test stays in the raw failure count so the discrepancy remains visible. [Whole-suite report](../compatibility/reports/test262-desktop-overview.md#annex-b-block-functions-named-arguments)
