#include "sub_screen/file_bytes.h"

#include "sub_screen/byte_view.h"

#include <fstream>
#include <iterator>

namespace dilemma::sub_screen {

std::vector<std::uint8_t> read_file(const std::filesystem::path& file)
{
    std::ifstream input(file, std::ios::binary);
    if (!input) {
        throw BadData("cannot open " + file.string());
    }
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

}
