#include "simdjson.h"
#include <iostream>
#include <string_view>

using namespace simdjson;

int main() {
    dom::parser dp;
    ondemand::parser op;
    padded_string ps(std::string_view(R"({"ab":42,"a":[10,20,30]})"));

    // Invalid JSONPath: unseparated characters immediately after "]" must be rejected
    // with INVALID_JSON_POINTER rather than silently concatenated onto the previous token.
    const std::string_view bad_paths[] = {
        "$['a']b",
        "$[\"a\"]b",
        "$.a[0]1",
        "$.a[1]extra",
    };

    dom::element de;
    if (dp.parse(ps).get(de) != SUCCESS) return 2;
    for (std::string_view path : bad_paths) {
        dom::element dt;
        error_code derr = de.at_path(path).get(dt);
        if (derr != INVALID_JSON_POINTER) {
            std::cerr << "DOM at_path(" << path << ") expected INVALID_JSON_POINTER, got "
                      << error_message(derr) << "\n";
            return 1;
        }
        ondemand::document doc;
        if (op.iterate(ps).get(doc) != SUCCESS) return 2;
        ondemand::value ov;
        error_code oerr = doc.at_path(path).get(ov);
        if (oerr != INVALID_JSON_POINTER) {
            std::cerr << "OnDemand at_path(" << path << ") expected INVALID_JSON_POINTER, got "
                      << error_message(oerr) << "\n";
            return 1;
        }
    }
    return 0;
}
