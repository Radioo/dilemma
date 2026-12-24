#include "sub_screen/kana.h"

#include <cstddef>
#include <string_view>

namespace dilemma::sub_screen {

namespace {

struct KanaTable {
    std::wstring_view from;
    std::wstring_view to;
};

constexpr KanaTable voicing{
    .from = L"うぅかきくけこさしすせそたちつってとはひふへほ"
            L"ヴがぎぐげござじずぜぞだぢづでどばびぶべぼぱぴぷぺぽ",
    .to = L"ヴヴがぎぐげござじずぜぞだぢづづでどばびぶべぼ"
          L"うかきくけこさしすせそたちつてとはひふへほばびぶべぼ",
};
constexpr KanaTable half_voicing{
    .from = L"はひふへほばびぶべぼぱぴぷぺぽ",
    .to = L"ぱぴぷぺぽぱぴぷぺぽはひふへほ",
};
constexpr KanaTable resizing{
    .from = L"あいうえおつやゆよぁぃぅぇぉっゃゅょヴづ",
    .to = L"ぁぃぅぇぉっゃゅょあいうえおつやゆよぅっ",
};

static_assert(voicing.from.size() == voicing.to.size());
static_assert(half_voicing.from.size() == half_voicing.to.size());
static_assert(resizing.from.size() == resizing.to.size());

std::optional<wchar_t> converted(const KanaTable& table, wchar_t kana)
{
    const std::size_t position = table.from.find(kana);
    return position == std::wstring_view::npos ? std::nullopt : std::optional(table.to[position]);
}

}

std::optional<wchar_t> voiced(wchar_t kana)
{
    return converted(voicing, kana);
}

std::optional<wchar_t> half_voiced(wchar_t kana)
{
    return converted(half_voicing, kana);
}

std::optional<wchar_t> resized(wchar_t kana)
{
    return converted(resizing, kana);
}

}
