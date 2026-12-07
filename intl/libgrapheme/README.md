# Portable segmentation backend

The optional Segmenter build uses the character, word and sentence algorithms
from [libgrapheme 2.0.2](https://dl.suckless.org/libgrapheme/libgrapheme-2.0.2.tar.gz).
The release archive SHA-256 is
`a68bbddde76bd55ba5d64116ce5e42a13df045c81c0852de9ab60896aa143125`.
See LICENSE and LICENSE-UNICODE for redistribution terms.

The generated Unicode 15.0 property tables use sorted ranges to fit the S31
flash budget. Each entry packs the first code point and a five-bit property
value. The three upstream property accessors call the binary search in
`src/util.h`. The boundary algorithms themselves are unchanged.

To reproduce the tables, unpack the release, run
`make gen/character.h gen/word.h gen/sentence.h` in its root, then run
`python3 intl/generate-segment-tables.py /path/to/libgrapheme-2.0.2` from
the engine checkout. To regenerate the JavaScript binding bytecode, run
`qjsc -C -ss -N qjsc_segmenter -o intl/segmenter.h intl/segmenter.js`
using the engine's host compiler.
