"""T4 patch for the staged ReactOS DDK wdm.h (MSVC compatibility).

1. Prepend shim: _ANONYMOUS_UNION / _ANONYMOUS_STRUCT / __extension__
   (mingw-w64 _mingw.h defines the first two as __MINGW_EXTENSION=__extension__;
    MSVC supports anonymous struct/union natively, so all three go empty).
2. Drop ReactOS's `typedef enum _SUITE_TYPE {...} SUITE_TYPE;` which collides
   with the MS ntdef.h version (MS enum is a strict superset, same order).
Byte-safe, no re-encoding.
"""
P = r'C:\Users\norum\re_rob\T4_scratch\spuf\vendor\wdk\Include\10.0.26100.0\km\wdm.h'

d = open(P, 'rb').read()
before = len(d)

shim = (b'/* T4 rebuild MSVC shim (mingw-w64 _mingw.h compat, see REBUILD_CHECK.md) */\r\n'
        b'#ifndef _ANONYMOUS_UNION\r\n'
        b'#define _ANONYMOUS_UNION\r\n'
        b'#endif\r\n'
        b'#ifndef _ANONYMOUS_STRUCT\r\n'
        b'#define _ANONYMOUS_STRUCT\r\n'
        b'#endif\r\n'
        b'#ifndef __extension__\r\n'
        b'#define __extension__\r\n'
        b'#endif\r\n')

assert d.count(b'typedef enum _SUITE_TYPE {') == 1, 'SUITE_TYPE block count != 1'
i = d.index(b'typedef enum _SUITE_TYPE {')
j = d.index(b'} SUITE_TYPE;', i) + len(b'} SUITE_TYPE;')
removed = d[i:j]
d = shim + d[:i] + d[j:]

open(P, 'wb').write(d)
print('shim prepended, SUITE_TYPE block removed (%d bytes), %d -> %d' %
      (len(removed), before, len(d)))