// Fuzzes the allocation-free string splitter (src/string_split.h): the first byte picks the delimiter length.
#include <cstddef>
#include <cstdint>

#define STRINGSPLIT_IMPLEMENTATION
#include "string_split.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if(size < 1) return -1; // The first byte selects the delimiter length, so an empty input has none.
    const size_t delim_len = 1 + (data[0] % 4);
    if(size < 1 + delim_len) return -1;
    const std::string_view delim(reinterpret_cast<const char*>(data + 1), delim_len);
    const std::string_view body(reinterpret_cast<const char*>(data + 1 + delim_len), size - 1 - delim_len);

    string_split split(body, delim);
    size_t total = 0;
    while(!split.reached_the_end() && !split.failed())
    {
        total += split.next().size();
    }
    split.next(); // Past the end: must report failure, not misbehave.
    return total > size ? -1 : 0;
}
