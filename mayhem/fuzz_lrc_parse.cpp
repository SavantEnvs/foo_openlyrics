// Fuzzes the LRC / plain-text lyric parser (src/parsers/lrc.cpp): parse, re-serialise both ways, re-parse.
#include "parsers.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    LyricDataCommon common {};
    const std::string_view text(reinterpret_cast<const char*>(data), size);

    LyricData parsed = parsers::lrc::parse(common, text);
    for(const LyricDataLine& line : parsed.lines)
    {
        if(line.timestamp != DBL_MAX) parsers::lrc::print_timestamp(line.timestamp);
    }
    for(size_t i = 0; i < parsed.lines.size(); i++) parsed.LineTimestamp(i);
    parsed.IsTimestamped();

    const std::tstring merged = parsers::lrc::expand_text(parsed, true);
    const std::tstring plain = parsers::lrc::expand_text(parsed, false);

    // The editor re-parses the expanded text.
    LyricData reparsed = parsers::lrc::parse(common, from_tstring(merged));
    parsers::lrc::expand_text(reparsed, true);
    parsers::lrc::set_offset_tag(reparsed, 1.25);
    parsers::lrc::remove_offset_tag(reparsed);
    (void)plain;
    return 0;
}
