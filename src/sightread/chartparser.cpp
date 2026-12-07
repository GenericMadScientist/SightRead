#include "sightread/chartparser.hpp"
#include "sightread/detail/chart.hpp"
#include "sightread/detail/chartconverter.hpp"
#include "sightread/detail/stringutil.hpp"

SightRead::Song SightRead::ChartParser::parse(std::string_view data) const
{
    const auto utf8_string = SightRead::Detail::to_utf8_string(data);
    const auto chart = SightRead::Detail::parse_chart(utf8_string);
    const auto converter
        = SightRead::Detail::ChartConverter(m_metadata, m_parser_options);
    return converter.convert(chart);
}
