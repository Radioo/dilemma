#include "games/gravity_wars/screen_changes.h"

#include "core/memory.h"

#include <cstdint>

namespace dilemma::gravity_wars::screen_changes {

namespace {

constexpr Field<std::uintptr_t> mailbox{0x10};
constexpr Field<std::uintptr_t> inbox{0x4};
constexpr Field<std::uintptr_t> messages{0x4};
constexpr Field<std::uintptr_t> first_message{0xC};
constexpr Field<std::uint32_t> message_target{0x4};
constexpr std::uint32_t end_of_messages = 0x7FFFFFFF;

}

bool waiting(std::uintptr_t screens)
{
    const std::uintptr_t list = messages.get(inbox.get(mailbox.get(screens)));
    return message_target.get(first_message.get(list)) != end_of_messages;
}

}
