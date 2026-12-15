#pragma once

#include "features/machine_handover.h"

#include <cstdint>
#include <functional>
#include <unordered_map>

namespace dilemma {

template <typename Value> class FrameStartReads {
public:
    Value at(std::uintptr_t caller, std::uint64_t update, const std::function<Value()>& read)
    {
        const auto last = m_reads.find(caller);
        if (last != m_reads.end() && machine_handover::frame_start(last->second.update)
            && machine_handover::later_in_same_frame(last->second.update, update)) {
            return last->second.value;
        }
        const Value value = read();
        m_reads.insert_or_assign(caller, Read{.update = update, .value = value});
        return value;
    }

private:
    struct Read {
        std::uint64_t update;
        Value value;
    };

    std::unordered_map<std::uintptr_t, Read> m_reads;
};

}
