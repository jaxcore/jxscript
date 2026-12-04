"""Generate bounded collation element tables with ICU 77.1 (CLDR 47)."""
import argparse
import ctypes as C
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("icu_library", help="Path to the ICU 77.1 i18n shared library")
icu = C.CDLL(parser.parse_args().icu_library)

def bind(name, result, *args):
    function = getattr(icu, name + "_77")
    function.restype = result
    function.argtypes = args
    return function

ptr, i32, u16 = C.c_void_p, C.c_int32, C.c_uint16
status_ptr = C.POINTER(i32)
version = (C.c_uint8 * 4)()
bind("u_getVersion", None, C.POINTER(C.c_uint8))(version)
assert tuple(version[:2]) == (77, 1)
open_collator = bind("ucol_open", ptr, C.c_char_p, status_ptr)
close_collator = bind("ucol_close", None, ptr)
open_elements = bind("ucol_openElements", ptr, ptr, C.POINTER(u16), i32, status_ptr)
next_element = bind("ucol_next", i32, ptr, status_ptr)
sort_key = bind("ucol_getSortKey", i32, ptr, C.POINTER(u16), i32, C.POINTER(C.c_uint8), i32)
close_elements = bind("ucol_closeElements", None, ptr)

def elements(collator, cp):
    status = i32()
    text = (u16 * 1)(cp)  # ICU borrows the buffer until the iterator is closed.
    it = open_elements(collator, text, 1, C.byref(status))
    assert it and status.value <= 0
    result = []
    while True:
        weight = next_element(it, C.byref(status))
        assert status.value <= 0
        if weight == -1:
            break
        result.extend((weight >> 16 & 65535, weight >> 8 & 255, weight & 255))
    close_elements(it)
    return tuple(result)

header = ["/* Generated from ICU 77.1 / CLDR 47. See LICENSE-UNICODE.txt. */"]
def array(name, values):
    header.append("static const uint16_t jx_collation_" + name + "[] = {")
    for i in range(0, len(values), 16):
        header.append("    " + ", ".join(map(str, values[i:i+16])) + ",")
    header.append("};")

ranges = (("latin", 0, 0x300), ("marks", 0x300, 0x370),
          ("thai", 0xe00, 0xe80), ("punct", 0x2000, 0x2070))
pool = [0]
offsets = {}
base = {}
for name, locale in (("root","root"), ("phonebk","de@collation=phonebook"),
                     ("search","de@collation=search"), ("eor","de@collation=eor"),
                     ("thai_sort","th")):
    status = i32()
    collator = open_collator(locale.encode(), C.byref(status))
    assert collator and status.value <= 0
    if name == "thai_sort":
        # Element iteration returns unreordered primaries. The Thai locale moves
        # the Thai script before Latin. Obtain its relocated lead byte from ICU.
        ka = 0xe01
        key = (C.c_uint8 * 32)()
        sort_key(collator,(u16 * 1)(ka),1,key,len(key))
        thai_lead = elements(collator,ka)[0] >> 8
        reordered_lead = key[0]
    changes = []
    for block, start, end in ranges:
        indices = []
        for cp in range(start,end):
            weights = elements(collator,cp)
            if name == "thai_sort":
                weights = tuple((reordered_lead << 8 | w & 255)
                                if i % 3 == 0 and w >> 8 == thai_lead else w
                                for i,w in enumerate(weights))
            if weights not in offsets:
                offsets[weights] = len(pool)
                pool.extend((len(weights), *weights))
            offset = offsets[weights]
            if name == "root":
                base[cp] = offset
                indices.append(offset)
            elif offset != base[cp]:
                changes.extend((cp,offset))
        if name == "root":
            array(block,indices)
    if name != "root":
        array(name,changes)
    close_collator(collator)
assert len(pool) < 65536
array("weights",pool)
Path(__file__).with_name("collation-data.inc").write_text("\n".join(header) + "\n")
