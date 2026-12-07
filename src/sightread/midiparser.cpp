#include "sightread/midiparser.hpp"
#include "sightread/detail/midiconverter.hpp"

SightRead::Song
SightRead::MidiParser::parse(std::span<const std::uint8_t> data) const
{
    const auto midi = SightRead::Detail::parse_midi(data);

    const auto converter
        = SightRead::Detail::MidiConverter(m_metadata, m_parser_options);
    return converter.convert(midi);
}
