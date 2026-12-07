#ifndef SIGHTREAD_DETAIL_MIDICONVERTER_HPP
#define SIGHTREAD_DETAIL_MIDICONVERTER_HPP

#include <optional>
#include <string>

#include "sightread/detail/midi.hpp"
#include "sightread/metadata.hpp"
#include "sightread/parseroptions.hpp"
#include "sightread/song.hpp"
#include "sightread/songparts.hpp"

namespace SightRead::Detail {
class MidiConverter {
private:
    SightRead::Metadata m_metadata;
    SightRead::ParserOptions m_parser_options;

    [[nodiscard]] std::optional<SightRead::Instrument>
    midi_section_instrument(const std::string& track_name) const;
    void process_instrument_track(
        const std::string& track_name,
        const SightRead::Detail::MidiTrack& track, SightRead::Song& song,
        std::optional<SightRead::Tick> coda_event_time) const;
    [[nodiscard]] int sustain_cutoff_threshold(int resolution) const;

public:
    MidiConverter(SightRead::Metadata metadata,
                  SightRead::ParserOptions parser_options);
    [[nodiscard]] SightRead::Song
    convert(const SightRead::Detail::Midi& midi) const;
};
}

#endif
