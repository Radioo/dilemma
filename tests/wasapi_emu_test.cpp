#include "core/wasapi_emu.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <windows.h>

#include <audioclient.h>
#include <mmdeviceapi.h>

#include <algorithm>
#include <cstdint>
#include <thread>
#include <tuple>
#include <vector>

namespace wasapi_emu = dilemma::wasapi_emu;

namespace {

constexpr UINT32 block_frames = 441;
constexpr WORD channels = 6;
constexpr std::int32_t half_scale = 1 << 30;
constexpr DWORD longest_wait_ms = 1000;

WAVEFORMATEX pcm(WORD channel_count, WORD bits)
{
    const auto frame_bytes = static_cast<WORD>(channel_count * bits / 8);
    return {WAVE_FORMAT_EXTENSIBLE, channel_count, 44100, 44100U * frame_bytes, frame_bytes, bits, 0};
}

IAudioClient& activate()
{
    IMMDevice* device = nullptr;
    REQUIRE(wasapi_emu::create_enumerator({.channels = channels, .frames = block_frames})
                ->GetDefaultAudioEndpoint(eRender, eConsole, &device)
        == S_OK);
    void* client = nullptr;
    REQUIRE(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, &client) == S_OK);
    return *static_cast<IAudioClient*>(client);
}

std::vector<float> block_of(float sample)
{
    return std::vector(static_cast<std::size_t>(block_frames) * channels, sample);
}

std::vector<float> render(std::int64_t audible_qpc)
{
    std::vector<float> out = block_of(0.0F);
    wasapi_emu::render(out.data(), block_frames, audible_qpc);
    return out;
}

std::int64_t qpc_of_two_blocks()
{
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    return frequency.QuadPart / 50;
}

class Game {
public:
    Game() { m_client.SetEventHandle(m_wanted); }
    ~Game()
    {
        m_client.Stop();
        CloseHandle(m_wanted);
    }
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
    Game(Game&&) = delete;
    Game& operator=(Game&&) = delete;

    [[nodiscard]] bool asked() const { return WaitForSingleObject(m_wanted, 0) == WAIT_OBJECT_0; }

    std::vector<float> rendered_with(std::int32_t sample, std::int64_t audible_qpc)
    {
        m_client.Start();
        const std::jthread mixer([this, sample] { play_one_block(sample); });
        return render(audible_qpc);
    }

private:
    void play_one_block(std::int32_t sample)
    {
        void* service = nullptr;
        if (m_client.GetService(__uuidof(IAudioRenderClient), &service) != S_OK
            || WaitForSingleObject(m_wanted, longest_wait_ms) != WAIT_OBJECT_0) {
            return;
        }
        auto* output = static_cast<IAudioRenderClient*>(service);
        BYTE* data = nullptr;
        output->GetBuffer(block_frames, &data);
        std::ranges::fill_n(reinterpret_cast<std::int32_t*>(data), block_frames * channels, sample);
        output->ReleaseBuffer(block_frames, 0);
    }

    IAudioClient& m_client = activate();
    HANDLE m_wanted = CreateEventW(nullptr, FALSE, FALSE, nullptr);
};

}

TEST_CASE("only the opened number of 32-bit channels in exclusive mode is supported")
{
    IAudioClient& client = activate();
    const auto [mode, format, answer] = GENERATE(
        table<AUDCLNT_SHAREMODE, WAVEFORMATEX, HRESULT>({{AUDCLNT_SHAREMODE_EXCLUSIVE, pcm(channels, 32), S_OK},
            {AUDCLNT_SHAREMODE_SHARED, pcm(channels, 32), AUDCLNT_E_UNSUPPORTED_FORMAT},
            {AUDCLNT_SHAREMODE_EXCLUSIVE, pcm(2, 32), AUDCLNT_E_UNSUPPORTED_FORMAT},
            {AUDCLNT_SHAREMODE_EXCLUSIVE, pcm(channels, 16), AUDCLNT_E_UNSUPPORTED_FORMAT}}));

    CHECK(client.IsFormatSupported(mode, &format, nullptr) == answer);
}

TEST_CASE("a block is the driver's buffer")
{
    UINT32 frames = 0;
    REQUIRE(activate().GetBufferSize(&frames) == S_OK);
    CHECK(frames == block_frames);
}

TEST_CASE("a rendered block is the one the game releases when it is asked for")
{
    CHECK(Game().rendered_with(half_scale, 1) == block_of(0.5F));
}

TEST_CASE("a stopped client is silent")
{
    const Game game;

    CHECK(render(1) == block_of(0.0F));
}

TEST_CASE("a stopped client is not asked for a block")
{
    const Game game;
    static_cast<void>(render(1));

    CHECK_FALSE(game.asked());
}

TEST_CASE("the newest mixed block ends two blocks after the played one starts being heard")
{
    static_cast<void>(Game().rendered_with(0, 5000));

    CHECK(wasapi_emu::mixed_end_qpc() == 5000 + qpc_of_two_blocks());
}
