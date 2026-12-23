// Runs upstream's own MVTF unit tests (compiled from src/*.cpp with normal flags) plus extra
// known-answer checks on the LRC parser. Prints "SELFTEST passed=N failed=M" for mayhem/test.sh.
#include "parsers.h"

int mayhem_run_mvtf_tests(int* passed, int* failed);

static int g_pass = 0, g_fail = 0;
#define EXPECT(c) do { if(c) g_pass++; else { g_fail++; std::printf("EXPECT failed: %s (line %d)\n", #c, __LINE__); } } while(0)

int main()
{
    mayhem_run_mvtf_tests(&g_pass, &g_fail);

    LyricDataCommon common {};
    LyricData d = parsers::lrc::parse(common, "[ar:Artist]\n[ti:Song]\n[offset:500]\n[00:01.50]first\n[00:03.00]second");
    EXPECT(d.tags.size() == 3);
    EXPECT(d.lines.size() == 2);
    EXPECT(d.timestamp_offset == 0.5);
    EXPECT(d.lines[0].timestamp == 1.5);
    EXPECT(d.lines[0].text == L"first");
    EXPECT(d.lines[1].timestamp == 3.0);
    EXPECT(d.lines[1].text == L"second"); // no trailing newline (upstream fix f9de2ac769)
    std::tstring out = parsers::lrc::expand_text(d, false);
    EXPECT(out == L"[ar:Artist]\r\n[ti:Song]\r\n[offset:500]\r\n\r\n[00:01.50]first\r\n[00:03.00]second\r\n");

    LyricData u = parsers::lrc::parse(common, "plain one\nplain two\n");
    EXPECT(u.lines.size() == 2 && !u.IsTimestamped());

    double ts = 0;
    EXPECT(parsers::lrc::try_parse_timestamp("[01:02.50]", ts) && ts == 62.5);
    EXPECT(parsers::lrc::print_timestamp(62.5) == "[01:02.50]");

    std::printf("SELFTEST passed=%d failed=%d\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
