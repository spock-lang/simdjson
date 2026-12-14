#include "simdjson.h"
#include <iostream>
#include <string_view>

using namespace simdjson;

int main() {
    dom::parser dp;
    ondemand::parser op;
    padded_string ps(std::string_view(R"({"x":42,"s":"hi"})"));

    // RFC 6901 §3: every "~" in a JSON Pointer must be followed by "0" or "1".
    // When traversing past a scalar value, a valid first "~0"/"~1" must NOT mask
    // a subsequent invalid "~2" or trailing "~" escape.
    const std::string_view bad_ptrs[] = {
        "/x/~0~2",
        "/x/~1/bad~",
        "/s/a~0b/c~9d",
        "/x/~0/~",
    };

    dom::element de;
    if (dp.parse(ps).get(de) != SUCCESS) return 2;
    for (std::string_view ptr : bad_ptrs) {
        dom::element dt;
        error_code derr = de.at_pointer(ptr).get(dt);
        if (derr != INVALID_JSON_POINTER) {
            std::cerr << "DOM at_pointer(" << ptr << ") expected INVALID_JSON_POINTER, got "
                      << error_message(derr) << "\n";
            return 1;
        }
        ondemand::document doc;
        if (op.iterate(ps).get(doc) != SUCCESS) return 2;
        ondemand::value ov;
        error_code oerr = doc.at_pointer(ptr).get(ov);
        if (oerr != INVALID_JSON_POINTER) {
            std::cerr << "OnDemand at_pointer(" << ptr << ") expected INVALID_JSON_POINTER, got "
                      << error_message(oerr) << "\n";
            return 1;
        }
    }

    // Sanity check: well-formed pointer with multiple valid escapes still returns NO_SUCH_FIELD.
    {
        dom::element dt;
        if (de.at_pointer("/x/~0~1/~0").get(dt) != NO_SUCH_FIELD) return 1;
        ondemand::document doc;
        if (op.iterate(ps).get(doc) != SUCCESS) return 2;
        ondemand::value ov;
        if (doc.at_pointer("/x/~0~1/~0").get(ov) != NO_SUCH_FIELD) return 1;
    }
    return 0;
}
