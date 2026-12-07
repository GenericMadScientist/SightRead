#include <cstddef>
#include <string_view>

#include "sightread/chartparser.hpp"

extern "C" int LLVMFuzzerTestOneInput(const char* data, size_t size)
{
    const std::string_view chart {data, size};
    const SightRead::ChartParser parser {{}, {}};
    try {
        (void)parser.parse(chart);
        return 0;
    } catch (const SightRead::ParseError&) {
        return 0;
    }
}
