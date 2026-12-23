// Portable stand-ins for the host-bound functions that the compiled plugin sources link against:
// src/win32_util.cpp (Win32 MultiByteToWideChar), logging, metrics, preferences and metadata logging.
#include "stdafx.h"

#include "logging.h"
#include "lyric_metadata.h"
#include "metrics.h"
#include "preferences.h"
#include "win32_util.h"

#include <cwctype>

static std::wstring utf8_to_wide(std::string_view s)
{
    std::wstring out;
    size_t i = 0;
    while(i < s.size())
    {
        unsigned char c = static_cast<unsigned char>(s[i]);
        uint32_t cp = c;
        size_t extra = 0;
        if(c >= 0xF0 && c < 0xF8) { cp = c & 0x07; extra = 3; }
        else if(c >= 0xE0) { cp = c & 0x0F; extra = 2; }
        else if(c >= 0xC0) { cp = c & 0x1F; extra = 1; }
        if(c >= 0x80 && extra == 0) { out.push_back(0xFFFD); i++; continue; }
        if(i + extra >= s.size()) { out.push_back(0xFFFD); i++; continue; }
        bool ok = true;
        for(size_t k = 1; k <= extra; k++)
        {
            unsigned char cc = static_cast<unsigned char>(s[i + k]);
            if((cc & 0xC0) != 0x80) { ok = false; break; }
            cp = (cp << 6) | (cc & 0x3F);
        }
        if(!ok) { out.push_back(0xFFFD); i++; continue; }
        out.push_back(static_cast<wchar_t>(cp));
        i += extra + 1;
    }
    return out;
}

static std::string wide_to_utf8(std::wstring_view w)
{
    std::string out;
    for(wchar_t wc : w)
    {
        uint32_t cp = static_cast<uint32_t>(wc);
        if(cp < 0x80) out.push_back(static_cast<char>(cp));
        else if(cp < 0x800)
        {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
        else if(cp < 0x10000)
        {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
        else
        {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    return out;
}

std::tstring to_tstring(std::string_view s) { return utf8_to_wide(s); }
std::tstring to_tstring(const std::string& s) { return utf8_to_wide(s); }
std::tstring to_tstring(const pfc::string8& s) { return utf8_to_wide(s.c_str()); }
std::string from_tstring(std::tstring_view s) { return wide_to_utf8(s); }
std::string from_tstring(const std::tstring& s) { return wide_to_utf8(s); }
std::tstring normalise_utf8(std::tstring_view s) { return std::tstring(s); }

bool is_char_whitespace(TCHAR c) { return std::iswspace(static_cast<wint_t>(c)) != 0; }
size_t find_first_whitespace(const std::tstring_view str, size_t pos)
{
    for(size_t i = pos; i < str.length(); i++) if(is_char_whitespace(str[i])) return i;
    return std::tstring_view::npos;
}
size_t find_first_nonwhitespace(const std::tstring_view str, size_t pos)
{
    for(size_t i = pos; i < str.length(); i++) if(!is_char_whitespace(str[i])) return i;
    return std::tstring_view::npos;
}
size_t find_last_whitespace(const std::tstring_view str, size_t pos)
{
    if(str.empty()) return std::tstring_view::npos;
    for(size_t i = std::min(pos, str.length() - 1) + 1; i-- > 0;) if(is_char_whitespace(str[i])) return i;
    return std::tstring_view::npos;
}
size_t find_last_nonwhitespace(const std::tstring_view str, size_t pos)
{
    if(str.empty()) return std::tstring_view::npos;
    for(size_t i = std::min(pos, str.length() - 1) + 1; i-- > 0;) if(!is_char_whitespace(str[i])) return i;
    return std::tstring_view::npos;
}

void openlyrics_logging::printf(Level, const char*, ...) {}
void metrics::log_used_auto_edit() {}
void lyric_metadata_log_edit(const metadb_v2_rec_t&) {}
bool preferences::searching::exclude_trailing_brackets() { return true; }

// Minimal MVTF registry (upstream's mvtf.h implementation is Windows-only: it uses a DLL + QueryPerformanceCounter).
// Upstream's own MVTF_TEST cases register themselves here, and mayhem/selftest.cpp runs them.
#include "mvtf/mvtf.h"
#include <cstdlib>

static std::vector<mvtf_function_metadata>& mvtf_registry()
{
    static std::vector<mvtf_function_metadata> r;
    return r;
}
static bool g_mvtf_running = false;
int mvtf_register_function(MVTF_TEST_FUNCTION_TYPE* ptr, const char* name)
{
    mvtf_registry().push_back({ ptr, name });
    return static_cast<int>(mvtf_registry().size());
}
bool mvtf_is_running_tests() { return g_mvtf_running; }
int mayhem_run_mvtf_tests(int* passed, int* failed)
{
    g_mvtf_running = true;
    for(const mvtf_function_metadata& m : mvtf_registry())
    {
        int errors = 0;
        m.ptr(&errors);
        std::printf("[%s] %s\n", errors == 0 ? "PASSED" : "FAILED", m.name);
        (errors == 0 ? *passed : *failed)++;
    }
    return *failed == 0 ? 0 : 1;
}
