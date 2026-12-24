#include "sub_screen/movie_script.h"

#include "core/units.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <utility>
#include <variant>

namespace dilemma::sub_screen {

namespace {

enum class Opcode : std::uint8_t {
    end = 0x00,
    pop = 0x0D,
    get_variable = 0x0E,
    call_function = 0x1E,
    set_member = 0x2F,
    call_method = 0x32,
    store_register = 0x3F,
    push = 0x43,
    goto_frame = 0x47
};

namespace push_type {
constexpr std::uint8_t zero = 0;
constexpr std::uint8_t single = 1;
constexpr std::uint8_t integer = 7;
constexpr std::uint8_t short_string = 8;
constexpr std::uint8_t long_string = 9;
constexpr std::uint8_t method_names = 22;
constexpr std::uint8_t library_names = 39;
constexpr std::uint8_t real = 51;
constexpr std::uint8_t byte = 55;
}

constexpr std::uint8_t goto_frame_bias = 0x2;
constexpr std::size_t frame_bias_size = 2;

enum class Method {
    unknown,
    stop,
    goto_and_play,
    set_rect_mask
};

using Value = std::variant<std::monostate, double, std::string, Method>;

std::size_t operand_size(std::uint8_t type)
{
    constexpr std::array<std::uint8_t, 16> one_byte{4, 8, 16, 19, 22, 25, 28, 31, 36, 39, 42, 45, 48, 52, 55, 56};
    constexpr std::array<std::pair<std::uint8_t, std::size_t>, 6> wider{
        {{9, 2}, {17, 2}, {18, 3}, {push_type::single, 4}, {push_type::integer, 4}, {push_type::real, 8}}};
    for (const auto& [wide_type, size] : wider) {
        if (type == wide_type) {
            return size;
        }
    }
    return std::ranges::contains(one_byte, type) ? 1 : 0;
}

Method method_of(std::uint8_t type, std::uint8_t index)
{
    constexpr std::uint8_t stop_index = 0x40;
    constexpr std::uint8_t goto_and_play_index = 0x42;
    constexpr std::uint8_t set_rect_mask_index = 0x33;
    if (type == push_type::method_names && index == stop_index) {
        return Method::stop;
    }
    if (type == push_type::method_names && index == goto_and_play_index) {
        return Method::goto_and_play;
    }
    if (type == push_type::library_names && index == set_rect_mask_index) {
        return Method::set_rect_mask;
    }
    return Method::unknown;
}

float as_number(const Value& value)
{
    const double* number = std::get_if<double>(&value);
    return number != nullptr ? static_cast<float>(*number) : 0.0F;
}

class ScriptReader {
public:
    ScriptReader(ByteView code, const std::vector<std::string>& strings) : m_code(code), m_strings(&strings) {}

    Commands run()
    {
        while (m_at < m_code.size()) {
            const auto opcode = static_cast<Opcode>(m_code.u8(m_at++));
            if (opcode == Opcode::end) {
                break;
            }
            step(opcode);
        }
        return std::move(m_commands);
    }

private:
    void step(Opcode opcode)
    {
        switch (opcode) {
        case Opcode::push:
            push_items();
            return;
        case Opcode::call_method:
            call_method();
            return;
        case Opcode::pop:
            take();
            return;
        case Opcode::store_register:
            m_at += 1 + std::size_t{m_code.u8(m_at)};
            return;
        case Opcode::goto_frame:
            m_at += 1 + ((m_code.u8(m_at) & goto_frame_bias) != 0 ? frame_bias_size : 0);
            return;
        case Opcode::call_function:
        case Opcode::set_member:
            m_stack.clear();
            return;
        case Opcode::get_variable:
        case Opcode::end:
            return;
        }
        throw BadData("unknown script instruction");
    }

    void push_items()
    {
        const int count = m_code.u8(m_at++);
        for (int item = 0; item < count; ++item) {
            const std::uint8_t type = m_code.u8(m_at++);
            m_stack.push_back(read_item(type, m_at));
            m_at += operand_size(type);
        }
    }

    [[nodiscard]] Value read_item(std::uint8_t type, std::size_t at) const
    {
        switch (type) {
        case push_type::zero:
            return 0.0;
        case push_type::single:
            return double{m_code.f32(at)};
        case push_type::integer:
            return static_cast<double>(m_code.s32(at));
        case push_type::byte:
            return static_cast<double>(static_cast<std::int8_t>(m_code.u8(at)));
        case push_type::short_string:
            return m_strings->at(m_code.u8(at));
        case push_type::long_string:
            return m_strings->at(m_code.u16(at));
        case push_type::method_names:
        case push_type::library_names:
            return method_of(type, m_code.u8(at));
        default:
            return std::monostate{};
        }
    }

    Value take()
    {
        if (m_stack.empty()) {
            return std::monostate{};
        }
        Value top = std::move(m_stack.back());
        m_stack.pop_back();
        return top;
    }

    void call_method()
    {
        const Value name = take();
        take();
        const auto count = static_cast<std::size_t>(as_number(take()));
        std::vector<Value> arguments;
        for (std::size_t argument = 0; argument < count && !m_stack.empty(); ++argument) {
            arguments.push_back(take());
        }
        if (const Method* method = std::get_if<Method>(&name)) {
            run_method(*method, arguments);
        }
        m_stack.emplace_back(std::monostate{});
    }

    void run_method(Method method, const std::vector<Value>& arguments)
    {
        constexpr std::size_t mask_arguments = 5;
        if (method == Method::stop) {
            m_commands.emplace_back(Stop{});
        } else if (method == Method::goto_and_play && arguments.size() >= 2) {
            const std::string* label = std::get_if<std::string>(&arguments[1]);
            m_commands.emplace_back(label != nullptr
                    ? GotoAndPlay{.label = *label}
                    : GotoAndPlay{.frame = static_cast<int>(as_number(arguments[1])) - 1});
        } else if (method == Method::set_rect_mask && arguments.size() >= mask_arguments) {
            m_commands.emplace_back(SetMask{{.left = as_number(arguments[1]),
                .top = as_number(arguments[3]),
                .right = as_number(arguments[2]),
                .bottom = as_number(arguments[4])}});
        }
    }

    ByteView m_code;
    const std::vector<std::string>* m_strings;
    std::size_t m_at = 0;
    std::vector<Value> m_stack;
    Commands m_commands;
};

}

Commands read_script(ByteView code, const std::vector<std::string>& strings)
{
    return ScriptReader(code, strings).run();
}

}
