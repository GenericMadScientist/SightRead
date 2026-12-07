#ifndef SIGHTREAD_CHARTPARSER_HPP
#define SIGHTREAD_CHARTPARSER_HPP

#include <string_view>

#include "sightread/metadata.hpp"
#include "sightread/parseroptions.hpp"
#include "sightread/song.hpp"

namespace SightRead {
class ChartParser {
private:
    SightRead::Metadata m_metadata;
    SightRead::ParserOptions m_parser_options;

public:
    ChartParser(SightRead::Metadata metadata,
                SightRead::ParserOptions parser_options)
        : m_metadata {std::move(metadata)}
        , m_parser_options {std::move(parser_options)}
    {
    }
    [[nodiscard]] SightRead::Song parse(std::string_view data) const;
};
}

#endif
