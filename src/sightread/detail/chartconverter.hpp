#ifndef SIGHTREAD_DETAIL_CHARTCONVERTER_HPP
#define SIGHTREAD_DETAIL_CHARTCONVERTER_HPP

#include <utility>

#include "sightread/detail/chart.hpp"
#include "sightread/metadata.hpp"
#include "sightread/parseroptions.hpp"
#include "sightread/song.hpp"

namespace SightRead::Detail {
class ChartConverter {
private:
    SightRead::Metadata m_metadata;
    SightRead::ParserOptions m_parser_options;

public:
    ChartConverter(SightRead::Metadata metadata,
                   SightRead::ParserOptions parser_options)
        : m_metadata {std::move(metadata)}
        , m_parser_options {std::move(parser_options)}
    {
    }
    [[nodiscard]] SightRead::Song
    convert(const SightRead::Detail::Chart& chart) const;
};
}

#endif
