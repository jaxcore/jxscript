# Angular 20.3.0 core acceptance comparison

All 71 upstream files ran on desktop JXWebView (64 MiB test heap) and Chrome 156.0.8078.81. Both engines registered the same 2,575 cases. The separate counter smoke test passed on both.

| Engine | Passed | Failed | Skipped | Blocked files |
|---|---:|---:|---:|---:|
| JXWebView | 2,442 | 130 | 3 | 0 |
| Chrome | 2,572 | 0 | 3 | 0 |

The six previous Jasmine failures pass on both engines. 130 case outcomes differ across 14 files. [Full per-case JSON](angular-20.3.0-full-acceptance.json)

| Upstream spec file | Differences |
|---|---:|
| `security_spec.ts` | 74 |
| `animation_spec.ts` | 25 |
| `change_detection_signals_in_zones_spec.ts` | 13 |
| `after_render_hook_spec.ts` | 3 |
| `injector_profiler_spec.ts` | 3 |
| `chrome_dev_tools_performance_spec.ts` | 2 |
| `inherit_definition_feature_spec.ts` | 2 |
| `ng_module_spec.ts` | 2 |
| `change_detection_spec.ts` | 1 |
| `change_detection_transplanted_view_spec.ts` | 1 |
| `defer_spec.ts` | 1 |
| `hmr_spec.ts` | 1 |
| `i18n_spec.ts` | 1 |
| `renderer_factory_spec.ts` | 1 |

## Differing cases

### security_spec.ts

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `sandbox`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `sandbox` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `sandbox`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `sandbox` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `allow`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `allow` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `allow`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `allow` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `allowFullscreen`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `allowFullscreen` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `allowFullscreen`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `allowFullscreen` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `referrerPolicy`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `referrerPolicy` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `referrerPolicy`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `referrerPolicy` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `csp`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `csp` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `csp`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `csp` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `fetchPriority`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `fetchPriority` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `fetchPriority`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute (checking `fetchPriority` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a directive sets a security-sensitive attribute as a static attribute — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute on an <iframe> which also has a structural directive (*ngIf) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set between `src` and `srcdoc` — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a directive sets a security-sensitive attribute before setting `src` — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a directive sets an `src` and there was a security-sensitive attribute set in a template(directive attribute after `sandbox`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a directive sets an `src` and there was a security-sensitive attribute set in a template(directive attribute before `sandbox`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a directive sets a security-sensitive attribute and there was an `src` attribute set in a template(directive attribute after `src`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a security-sensitive attribute is set as a static attribute — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  Expected undefined to equal 'no-referrer'.
  ```

- iframe processing with ngDevMode = true should work when a directive sets a security-sensitive attribute and there was an `src` attribute set in a template(directive attribute before `src`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a directive that sets a security-sensitive attribute goes before the directive that sets an `src` attribute value — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a directive that sets a security-sensitive attribute has a host directive that sets an `src` attribute value — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true should work when a directive that sets an `src` has a host directive that sets a security-sensitive attribute value — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = true i18n should work when a security-sensitive attributes are marked for translation — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `sandbox`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `sandbox` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `sandbox`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `sandbox` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `allow`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `allow` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `allow`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `allow` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `allowFullscreen`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `allowFullscreen` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `allowFullscreen`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `allowFullscreen` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `referrerPolicy`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `referrerPolicy` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `referrerPolicy`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `referrerPolicy` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `csp`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `csp` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `csp`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `csp` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `fetchPriority`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `fetchPriority` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `fetchPriority`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute (checking `fetchPriority` and making sure it's case-insensitive) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a directive sets a security-sensitive attribute as a static attribute — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute on an <iframe> which also has a structural directive (*ngIf) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set between `src` and `srcdoc` — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a directive sets a security-sensitive attribute before setting `src` — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a directive sets an `src` and there was a security-sensitive attribute set in a template(directive attribute after `sandbox`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a directive sets an `src` and there was a security-sensitive attribute set in a template(directive attribute before `sandbox`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a directive sets a security-sensitive attribute and there was an `src` attribute set in a template(directive attribute after `src`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a security-sensitive attribute is set as a static attribute — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  Expected undefined to equal 'no-referrer'.
  ```

- iframe processing with ngDevMode = false should work when a directive sets a security-sensitive attribute and there was an `src` attribute set in a template(directive attribute before `src`) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a directive that sets a security-sensitive attribute goes before the directive that sets an `src` attribute value — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a directive that sets a security-sensitive attribute has a host directive that sets an `src` attribute value — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false should work when a directive that sets an `src` has a host directive that sets a security-sensitive attribute value — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```

- iframe processing with ngDevMode = false i18n should work when a security-sensitive attributes are marked for translation — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'https://angular.io/assets/images/logos/angular/angular.png'.
  ```


### animation_spec.ts

- Animation animate.leave should delay element removal when an animation is specified — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '<div id="root0" ng-version="0.0.0-PLACEHOLDER"><div><!--container--></div></div>' to contain 'class="fade"'.
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.leave should support string arrays — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '<div id="root3" ng-version="0.0.0-PLACEHOLDER"><div><!--container--></div></div>' to contain 'class="slide-out fade"'.
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.leave should support binding strings with spaces — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '<div id="root4" ng-version="0.0.0-PLACEHOLDER"><div><!--container--></div></div>' to contain 'class="slide-out fade"'.
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.leave should support multiple classes as a single string with spaces — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '<div id="root5" ng-version="0.0.0-PLACEHOLDER"><div><!--container--></div></div>' to contain 'class="slide-out fade"'.
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.leave should be host bindable — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '<div id="root7" ng-version="0.0.0-PLACEHOLDER"><!--container--></div>' to contain 'class="fade"'.
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.leave should be host bindable with brackets — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '<div id="root8" ng-version="0.0.0-PLACEHOLDER"><!--container--></div>' to contain 'class="fade"'.
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.leave should be host bindable with events — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected spy fadeCalled to have been called.
  ```

- Animation animate.leave should compose class list when host binding and regular binding — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '' to contain 'fade'.
  Expected '' to contain 'slide-out'.
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.leave should compose class list when host binding on a directive and regular binding — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '' to contain 'slide-out'.
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.leave should compose class list when host binding a string and regular class strings — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '' to contain 'slide-out fade'.
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.enter should apply classes on entry when animation is specified — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '<p>I should slide in</p>' to contain 'class="slide-in"'.
  ```

- Animation animate.enter should support binding syntax — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '<p>I should slide in</p>' to contain 'class="slide-in"'.
  ```

- Animation animate.enter should remove classes when animation is done — Chrome **pass**, JXWebView **fail**.

  ```text
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.enter should support function syntax — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '<p>I should slide in</p>' to contain 'class="slide-in"'.
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.enter should support string arrays — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '<p>I should slide in</p>' to contain 'class="slide-in fade-in"'.
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.enter should support binding to a string with a space — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '<p>I should slide in</p>' to contain 'class="slide-in fade-in"'.
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.enter should support multple classes as a single string separated by a space — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '<p>I should slide in</p>' to contain 'class="slide-in fade-in"'.
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.enter should support multple classes as a single string separated by a space — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '<p>I should slide in</p>' to contain 'class="slide-in fade-in"'.
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.enter should be host bindable — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '<div id="root23" ng-version="0.0.0-PLACEHOLDER"><p>I should fade</p></div>' to contain 'class="slide-in"'.
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.enter should be host bindable with brackets — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '<div id="root24" ng-version="0.0.0-PLACEHOLDER"><p>I should fade</p></div>' to contain 'class="slide-in"'.
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.enter should be host bindable with events — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected spy slideInCalled to have been called.
  ```

- Animation animate.enter should compose class list when host binding and regular binding — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '' to contain 'slide-in'.
  Expected '' to contain 'fade-in'.
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.enter should compose class list when host binding a string and regular class strings — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '' to contain 'slide-in fade-in'.
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.enter should always run animations for `@for` loops when adding and removing quickly — Chrome **pass**, JXWebView **fail**.

  ```text
  ReferenceError: AnimationEvent is not defined
  ```

- Animation animate.enter should always run animations for custom repeater loops when adding and removing quickly — Chrome **pass**, JXWebView **fail**.

  ```text
  ReferenceError: AnimationEvent is not defined
  ```


### change_detection_signals_in_zones_spec.ts

- CheckAlways components continues to refresh views until none are dirty — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to contain 'initial-initial'.
  Expected undefined to contain 'initial-new'.
  Expected undefined to contain 'new-newer'.
  ```

- CheckAlways components refreshes root view until it is no longer dirty — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to contain '0'.
  Expected undefined to contain '10'.
  ```

- CheckAlways components refreshes all views attached to ApplicationRef until no longer dirty — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal '2'.
  Expected undefined to equal '2'.
  ```

- OnPush components with signals should be able to write to signals during change-detecting a given template, in advance() — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to contain '1'.
  Expected undefined to contain 'force advance()'.
  ```

- OnPush components with signals should allow writing to signals during change-detecting a given template, at the end — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to be '1'.
  ```

- OnPush components with signals should allow writing to signals in afterViewInit — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to be 'false'.
  ```

- OnPush components with signals does not refresh view if signal marked dirty but did not change — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to contain 'initial'.
  Expected undefined to contain 'initial'.
  ```

- OnPush components with signals embedded views with a signal read after view creation during an update pass should work with native control flow — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to be 'new'.
  ```

- OnPush components with signals embedded views with a signal read after view creation during an update pass should work with createEmbeddedView — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to be 'new'.
  ```

- OnPush components with signals embedded views tracks signal updates if embedded view is change detected directly — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to contain 'initial'.
  Expected undefined to contain 'new'.
  ```

- OnPush components with signals embedded views tracks signal updates if embedded view is change detected directly before attaching — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to contain 'initial'.
  Expected undefined to contain 'new'.
  ```

- OnPush components with signals can refresh the root of change detection if updated after checked — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal '2'.
  ```

- OnPush components with signals destroys all signal consumers when destroying the view tree — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal '|2|2|'.
  Expected undefined to equal '|4|4|'.
  ```


### after_render_hook_spec.ts

- after render hooks browser allows writing to a signal in afterRender — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to be '1'.
  ```

- after render hooks browser allows updating state and calling markForCheck in afterRender — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to be '1'.
  ```

- after render hooks browser allows updating state and calling markForCheck in afterRender, outside of change detection — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to be '1'.
  ```


### injector_profiler_spec.ts

- getInjectorProviders should be able to determine import paths after module provider flattening in the standalone component case with lazy components — Chrome **pass**, JXWebView **fail**.

  ```text
  Error: NG04012: Outlet is not activated
  ```

- getInjectorProviders should be able to determine providers in a lazy route that has providers — Chrome **pass**, JXWebView **fail**.

  ```text
  Error: NG04012: Outlet is not activated
  ```

- getDependenciesFromInjectable should be able to determine which injector dependencies come from — Chrome **pass**, JXWebView **fail**.

  ```text
  Error: NG04012: Outlet is not activated
  ```


### chrome_dev_tools_performance_spec.ts

- Chrome DevTools Performance integration DI perf events should not crash when a HostAttributeToken is injected — Chrome **pass**, JXWebView **fail**.

  ```text
  Error: <spyOn> : timeStamp() method does not exist
  Usage: spyOn(<object>, <methodName>)
  ```

- Chrome DevTools Performance integration DI perf events should not crash when a string provider is injected — Chrome **pass**, JXWebView **fail**.

  ```text
  Error: <spyOn> : timeStamp() method does not exist
  Usage: spyOn(<object>, <methodName>)
  ```


### inherit_definition_feature_spec.ts

- inheritance of a component inherited by a component animations should compose animations (from super class) — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '' to be 'green'.
  ```

- inheritance of a component inherited by a bare class then by a component animations should compose animations across multiple inheritance levels — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '' to be 'green'.
  ```


### ng_module_spec.ts

- NgModule schemas should log an error about unknown element without CUSTOM_ELEMENTS_SCHEMA for element without dash in tag name — Chrome **pass**, JXWebView **fail**.

  ```text
  TypeError: cannot read property 'args' of undefined
  ```

- NgModule schemas should throw an error about unknown element without CUSTOM_ELEMENTS_SCHEMA for element without dash in tag name — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected function to throw an Error.
  ```


### change_detection_spec.ts

- change detection embedded views updating signal inside an EmbeddedView in a child component with OnPush inside a parent component with Default CD — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to be ''.
  Expected undefined to be 'initial'.
  Expected undefined to be 'new'.
  ```


### change_detection_transplanted_view_spec.ts

- change detection for transplanted views when detached backwards reference still updated if detaching root during change detection — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected undefined to equal 'initial'.
  Expected undefined to equal 'new'.
  ```


### defer_spec.ts

- @defer Router should inject correct `ActivatedRoutes` in components within defer blocks — Chrome **pass**, JXWebView **fail**.

  ```text
  Error: Timeout - Async function did not complete within 5000ms (set by jasmine.DEFAULT_TIMEOUT_INTERVAL)
  ```


### hmr_spec.ts

- hot module replacement should replace a component using shadow DOM encapsulation — Chrome **pass**, JXWebView **fail**.

  ```text
  TypeError: undefined is not a function
  ```


### i18n_spec.ts

- runtime i18n should support attributes multiple attributes — Chrome **pass**, JXWebView **fail**.

  ```text
  Expected '<input title="bonjour Angular - 0">' to equal '<input title="bonjour Angular - 0" placeholder="au revoir 0 - Angular">'.
  Expected '<input title="bonjour John - 5">' to equal '<input title="bonjour John - 5" placeholder="au revoir 5 - John">'.
  ```


### renderer_factory_spec.ts

- renderer factory lifecycle should pass in the component styles directly into the underlying renderer — Chrome **pass**, JXWebView **fail**.

  ```text
  TypeError: undefined is not a function
  ```
