/*---
flags: [module]
---*/
import * as script from './module-import-text.js';
import * as text from './module-import-text.js' with { type: 'text' };
import source from './module-import-text.js' with { type: 'text' };

export const marker = 'script namespace';

if (script.marker !== 'script namespace' || typeof source !== 'string' ||
    !source.includes("export const marker = 'script namespace'") ||
    text.default !== source) {
    throw new Error('A module can import its own source without sharing the script namespace');
}

const dynamic = await import('./module-import-text.js', { with: { type: 'text' } });
if (dynamic !== text || dynamic === script) {
    throw new Error('Static and dynamic text imports must share only the text namespace');
}
