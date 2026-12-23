// Fuzzes the lyric auto-edits (src/lyric_auto_edit.cpp) over lyrics parsed from arbitrary text.
#include "lyric_auto_edit.h"
#include "parsers.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    LyricDataCommon common {};
    const LyricData lyrics = parsers::lrc::parse(common, std::string_view(reinterpret_cast<const char*>(data), size));
    const metadb_v2_rec_t track {};

    const AutoEditType types[] = { AutoEditType::ReplaceHtmlEscapedChars, AutoEditType::RemoveRepeatedSpaces,
                                   AutoEditType::RemoveRepeatedBlankLines, AutoEditType::RemoveAllBlankLines,
                                   AutoEditType::ResetCapitalisation,      AutoEditType::FixMalformedTimestamps,
                                   AutoEditType::RemoveTimestamps,         AutoEditType::RemoveSurroundingWhitespace };
    for(AutoEditType type : types)
    {
        std::optional<LyricData> edited = auto_edit::RunAutoEdit(type, lyrics, track);
        if(edited.has_value()) parsers::lrc::expand_text(edited.value(), false);
    }
    return 0;
}
