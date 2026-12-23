// Linux stand-in for src/stdafx.h (which pulls in the Windows-only foobar2000 SDK, ATL and WTL).
// It declares just enough host types for the plugin's portable parsing code to compile unmodified.
#ifndef MAYHEM_SHIM_STDAFX_H
#define MAYHEM_SHIM_STDAFX_H
#define UNICODE 1
#include <cassert>
#include <cctype>
#include <cfloat>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwctype>

#include <algorithm>
#include <chrono>
#include <numeric>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

typedef wchar_t TCHAR;
#define _T(x) L##x
#define _istlower std::iswlower
#define _istupper std::iswupper
#define _totlower std::towlower
#define _totupper std::towupper
typedef long HRESULT;
typedef unsigned long t_ui_color;
struct t_ui_font_impl { int unused; };
typedef t_ui_font_impl t_ui_font;
struct GUID
{
    uint32_t Data1;
    uint16_t Data2, Data3;
    uint8_t Data4[8];
};

namespace pfc
{
    const size_t infinite_size = static_cast<size_t>(-1);
    struct string_part_ref
    {
        const char* ptr;
        size_t len;
    };
    inline string_part_ref string_part(const char* p, size_t n) { return { p, n }; }
    inline int stringCompareCaseInsensitiveEx(string_part_ref a, string_part_ref b)
    {
        size_t n = a.len < b.len ? a.len : b.len;
        for(size_t i = 0; i < n; i++)
        {
            int ca = std::tolower(static_cast<unsigned char>(a.ptr[i]));
            int cb = std::tolower(static_cast<unsigned char>(b.ptr[i]));
            if(ca != cb) return ca < cb ? -1 : 1;
        }
        return a.len == b.len ? 0 : (a.len < b.len ? -1 : 1);
    }
    class string8
    {
        std::string s;

    public:
        string8() = default;
        string8(const char* c) : s(c) {}
        const char* c_str() const { return s.c_str(); }
        size_t length() const { return s.length(); }
    };
}

struct uCallStackTracker
{
    explicit uCallStackTracker(const char*) {}
};

// Host (foobar2000) types referenced by tag_util.h / preferences.h signatures and by the host-only
// functions of tag_util.cpp. They are never exercised by the harnesses.
struct file_info
{
    size_t meta_find_ex(const char*, size_t) const { return pfc::infinite_size; }
    size_t meta_find(const char*) const { return pfc::infinite_size; }
    size_t meta_enum_value_count(size_t) const { return 0; }
    const char* meta_enum_value(size_t, size_t) const { return ""; }
    double get_length() const { return 0; }
};
struct file_info_ref
{
    const file_info& info() const { static file_info f; return f; }
    bool operator==(decltype(nullptr)) const { return true; }
    bool operator!=(decltype(nullptr)) const { return false; }
    const file_info_ref* operator->() const { return this; }
};
struct metadb_v2_rec_t
{
    file_info_ref info;
};
struct t_filestats2
{
    bool is_remote() const { return false; }
};
struct playable_location_impl
{
    const char* get_path() const { return ""; }
};
struct metadb_handle_v2;
struct metadb_handle
{
    const char* get_path() const { return ""; }
    t_filestats2 get_stats2_() const { return {}; }
    playable_location_impl get_location() const { return {}; }
};
struct metadb_handle_v2 : metadb_handle
{
    metadb_v2_rec_t query_v2() const { return {}; }
};
typedef const metadb_handle* metadb_handle_ptr;
namespace fb2k
{
    struct noAbort_t {};
    static noAbort_t noAbort;
}
namespace filesystem
{
    inline bool g_exists(const char*, fb2k::noAbort_t) { return false; }
}
#define FOOBAR2000_TARGET_VERSION 81
#endif
