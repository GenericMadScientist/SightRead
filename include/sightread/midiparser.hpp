#ifndef SIGHTREAD_MIDIPARSER_HPP
#define SIGHTREAD_MIDIPARSER_HPP

#include <cstdint>
#include <span>
#include <utility>

#include "sightread/metadata.hpp"
#include "sightread/parseroptions.hpp"
#include "sightread/song.hpp"

namespace SightRead {
class MidiParser {
private:
    SightRead::Metadata m_metadata;
    SightRead::ParserOptions m_parser_options;

public:
    MidiParser(SightRead::Metadata metadata,
               SightRead::ParserOptions parser_options)
        : m_metadata {std::move(metadata)}
        , m_parser_options {std::move(parser_options)}
    {
    }
    [[nodiscard]] SightRead::Song
    parse(std::span<const std::uint8_t> data) const;
};
}

#endif
