#include <pstdlib.h>

#include <func-export.h>

#include <decoders/unicode.h>

__PFUNC u32 px_utf8_decode(const char** s) {
    const unsigned char* p = (const unsigned char*)*s;
    u32 cp;

    if (p[0] < 0x80) {
        cp = p[0];
        *s += 1;
    } else if ((p[0] & 0xE0) == 0xC0) {
        cp = ((p[0] & 0x1F) << 6) | (p[1] & 0x3F);
        *s += 2;
    } else if ((p[0] & 0xF0) == 0xE0) {
        cp =((p[0] & 0x0F) << 12) |
            ((p[1] & 0x3F) << 6) |
            (p[2] & 0x3F);
        *s += 3;
    } else if ((p[0] & 0xF8) == 0xF0) { // 4-byte UTF-8
        cp = ((p[0] & 0x07) << 18) |
            ((p[1] & 0x3F) << 12) |
            ((p[2] & 0x3F) << 6) |
            (p[3] & 0x3F);
        *s += 4;
    } else {
        cp = '?';
        *s += 1;
    }
    return cp;
}

