#include "core/config.h"

#include <windows.h>

#include <array>
#include <charconv>
#include <cstdlib>
#include <string_view>
#include <system_error>

namespace dilemma {

namespace {

constexpr std::size_t value_capacity = 256;

struct IniKey {
    const char* section;
    const char* key;
    const char* fallback;
};

constexpr IniKey fps_enabled{"fps", "enabled", "1"};
constexpr IniKey audio_backend{"audio", "backend", "directsound"};
constexpr IniKey asio_device{"audio", "asio_device", ""};
constexpr IniKey asio_outputs{"audio", "asio_outputs", "2"};
constexpr IniKey offset_ms{"audio", "offset_ms", "0"};

constexpr IniKey sub_screen_enabled{"sub_screen", "enabled", "0"};

constexpr std::array all_keys{fps_enabled, audio_backend, asio_device, asio_outputs, offset_ms, sub_screen_enabled};

class IniFile {
public:
    explicit IniFile(const std::filesystem::path& path) : m_path(path.string()) {}

    void write_defaults() const
    {
        for (const IniKey& key : all_keys) {
            WritePrivateProfileStringA(key.section, key.key, key.fallback, m_path.c_str());
        }
    }

    [[nodiscard]] std::string text(const IniKey& key) const
    {
        std::array<char, value_capacity> value{};
        GetPrivateProfileStringA(
            key.section, key.key, key.fallback, value.data(), static_cast<DWORD>(value.size()), m_path.c_str());
        return value.data();
    }

    [[nodiscard]] bool flag(const IniKey& key) const { return text(key) != "0"; }

    [[nodiscard]] double number(const IniKey& key) const
    {
        const std::string value = text(key);
        std::string_view digits = value;
        if (digits.starts_with('+')) {
            digits.remove_prefix(1);
        }
        double parsed = 0.0;
        if (std::from_chars(digits.data(), digits.data() + digits.size(), parsed).ec != std::errc{}) {
            return 0.0;
        }
        return parsed;
    }

private:
    std::string m_path;
};

}

Config load_config(const std::filesystem::path& ini)
{
    const IniFile file(ini);
    if (!std::filesystem::exists(ini)) {
        file.write_defaults();
    }
    Config config;
    config.fps = file.flag(fps_enabled);
    config.audio_backend = file.text(audio_backend) == "asio" ? AudioBackend::asio : AudioBackend::direct_sound;
    config.asio_device = file.text(asio_device);
    config.asio_outputs = file.number(asio_outputs) == output_pairs::all_outputs ? output_pairs::all_outputs
                                                                                 : output_pairs::stereo_outputs;
    config.audio_offset_ms = file.number(offset_ms);
    config.sub_screen = file.flag(sub_screen_enabled);
    return config;
}

}
