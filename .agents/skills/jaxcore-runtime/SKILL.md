---
name: jaxcore-runtime
description: Change or diagnose the Jaxcore JS engine and native QuickJS bindings, including JSValue lifetime, async jobs, heap limits, and cross-host compatibility.
---

# Work on Jaxcore JS

For CommonJS resolution, Node builtins or Node-API addon behavior that only fails in a desktop helper, start in sibling `jxnode`, the QuickJS-NAPI fork linked to Jaxcore JS. For a page-to-helper issue trace the [Neutrino command and event path](../../../../jaxcore-neutrino/.agents/skills/jaxcore-build-neutrino/SKILL.md#trace-one-command-and-its-event).

Reduce the issue to the smallest JavaScript expression or C binding call that reproduces it. Run that case using the workspace's QuickJS build. Decide which layer first produces the incorrect observable result.

| Symptom | Start here |
| --- | --- |
| Language semantics, built-ins, parser or garbage collection fail in a bare runtime | `quickjs.c`, `quickjs.h`, engine tests, and the relevant compatibility fixture |
| A Jaxcore API fails only through its native binding | The library in sibling `jaxcore-libraries`, including its recording transport or host tests |
| A promise stalls, capability is absent, or input behaves differently on one platform | Inspect that host's plugin installer, pending-job pump, lifecycle, interrupt and time-budget handling |

For new or modified bindings, follow the ownership contract of each QuickJS function in the checked-out headers and implementation. Track which calls consume values, where a borrowed value must be duplicated, and who releases strings and retained handles. Exercise exception, teardown, and retry paths. Keep context-bound JS values within their owning runtime. For asynchronous behavior, test both promise settlement and disposal while work is pending.

Use `sh s31/smoke-host.sh` from this checkout as a quick native engine baseline. Add a focused regression that actually exercises the change. Consult `compatibility/README.md` when a framework or browser compatibility claim is involved. Rebuild the affected host with this checkout and confirm the intended sources were linked. For bytecode consumers, regenerate affected artifacts using the matching engine/tool configuration.

For a footprint claim compare equivalent profiles, inputs and build settings. Distinguish firmware size, static RAM, peak JS heap, and native allocations. On nRF54 test the headless Jaxcore JS path. JXQuickDraw cannot run on NRF54. A desktop pass does not establish embedded memory use or board execution.
