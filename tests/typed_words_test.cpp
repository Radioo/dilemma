#include "sub_screen/typed_words.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <string_view>

namespace dilemma::sub_screen {

namespace {

void type(TypedWords& typed, std::wstring_view letters)
{
    for (const wchar_t letter : letters) {
        typed.press({.letter = letter});
    }
}

}

TEST_CASE("a conversion key changes the last letter", "[typed_words]")
{
    const auto [action, before, after] = GENERATE(table<KeyAction, std::wstring_view, std::wstring_view>({
        {KeyAction::voice, L"あか", L"あが"},
        {KeyAction::voice, L"が", L"か"},
        {KeyAction::voice, L"っ", L"づ"},
        {KeyAction::voice, L"ぱ", L"ば"},
        {KeyAction::voice, L"う", L"ヴ"},
        {KeyAction::voice, L"ヴ", L"う"},
        {KeyAction::half_voice, L"は", L"ぱ"},
        {KeyAction::half_voice, L"ば", L"ぱ"},
        {KeyAction::half_voice, L"ぽ", L"ほ"},
        {KeyAction::resize, L"や", L"ゃ"},
        {KeyAction::resize, L"ょ", L"よ"},
        {KeyAction::resize, L"づ", L"っ"},
    }));
    TypedWords typed;
    type(typed, before);
    CHECK(typed.press({.action = action}));
    CHECK(typed.words() == after);
}

TEST_CASE("a conversion key leaves a letter without a pair alone", "[typed_words]")
{
    TypedWords typed;
    type(typed, L"ま");
    CHECK_FALSE(typed.press({.action = KeyAction::voice}));
    CHECK_FALSE(typed.press({.action = KeyAction::half_voice}));
    CHECK_FALSE(typed.press({.action = KeyAction::resize}));
    CHECK(typed.words() == L"ま");
}

TEST_CASE("the box takes sixteen letters", "[typed_words]")
{
    TypedWords typed;
    type(typed, L"ABCDEFGHIJKLMNOPQ");
    CHECK(typed.words() == L"ABCDEFGHIJKLMNOP");
}

TEST_CASE("a space needs a word before it", "[typed_words]")
{
    TypedWords typed;
    CHECK_FALSE(typed.press({.action = KeyAction::space}));
    type(typed, L"A");
    CHECK(typed.press({.action = KeyAction::space}));
    CHECK_FALSE(typed.press({.action = KeyAction::space}));
    CHECK(typed.words() == L"A ");
}

TEST_CASE("the delete key takes the last letter", "[typed_words]")
{
    TypedWords typed;
    CHECK_FALSE(typed.press({.action = KeyAction::erase}));
    type(typed, L"AB");
    CHECK(typed.press({.action = KeyAction::erase}));
    CHECK(typed.words() == L"A");
}

TEST_CASE("the box shows wide spaces and spells the voiced u", "[typed_words]")
{
    TypedWords typed;
    type(typed, L"ヴ");
    typed.press({.action = KeyAction::space});
    type(typed, L"A");
    CHECK(typed.shown() == L"う\"\u3000A");
}

}
