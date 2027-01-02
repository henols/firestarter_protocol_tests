/*
 * A JSON string, for the lines of the test program and for the statistics
 * of an adapter.
 */

#pragma once

#include <stdio.h>

#include <string>

namespace ds {

inline std::string json(const std::string& s) {
    std::string out = "\"";
    for (const char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            default:
                if ((unsigned char)c < 0x20) {
                    char b[8];
                    snprintf(b, sizeof b, "\\u%04x", (unsigned)c);
                    out += b;
                } else {
                    out += c;
                }
        }
    }
    return out + "\"";
}

}  // namespace ds
