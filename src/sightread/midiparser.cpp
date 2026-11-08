#include <utility>

#include "sightread/detail/midiconverter.hpp"
#include "sightread/midiparser.hpp"

SightRead::MidiParser::MidiParser(SightRead::Metadata metadata)
    : m_metadata {std::move(metadata)}
    , m_permitted_instruments {SightRead::all_instruments()}
    , m_permit_solos {true}
    , m_allow_open_chords {true}
    , m_use_sustain_cutoff_threshold {true}
    , m_normalise_disjoint_sustains {false}
    , m_consecutive_note_ons_cancel {false}
    , m_parse_per_difficulty_sp {false}
{
}

SightRead::MidiParser& SightRead::MidiParser::permit_instruments(
    std::set<SightRead::Instrument> permitted_instruments)
{
    m_permitted_instruments = std::move(permitted_instruments);
    return *this;
}

SightRead::MidiParser& SightRead::MidiParser::parse_solos(bool permit_solos)
{
    m_permit_solos = permit_solos;
    return *this;
}

SightRead::MidiParser&
SightRead::MidiParser::allow_open_chords(bool allow_open_chords)
{
    m_allow_open_chords = allow_open_chords;
    return *this;
}

SightRead::MidiParser& SightRead::MidiParser::use_sustain_cutoff_threshold(
    bool use_sustain_cutoff_threshold)
{
    m_use_sustain_cutoff_threshold = use_sustain_cutoff_threshold;
    return *this;
}

SightRead::MidiParser& SightRead::MidiParser::normalise_disjoint_sustains(
    bool normalise_disjoint_sustains)
{
    m_normalise_disjoint_sustains = normalise_disjoint_sustains;
    return *this;
}

SightRead::MidiParser& SightRead::MidiParser::consecutive_note_ons_cancel(
    bool consecutive_note_ons_cancel)
{
    m_consecutive_note_ons_cancel = consecutive_note_ons_cancel;
    return *this;
}

SightRead::MidiParser&
SightRead::MidiParser::parse_per_difficulty_sp(bool parse_per_difficulty_sp)
{
    m_parse_per_difficulty_sp = parse_per_difficulty_sp;
    return *this;
}

SightRead::Song
SightRead::MidiParser::parse(std::span<const std::uint8_t> data) const
{
    const auto midi = SightRead::Detail::parse_midi(data);

    const auto converter
        = SightRead::Detail::MidiConverter(m_metadata)
              .permit_instruments(m_permitted_instruments)
              .parse_solos(m_permit_solos)
              .allow_open_chords(m_allow_open_chords)
              .use_sustain_cutoff_threshold(m_use_sustain_cutoff_threshold)
              .normalise_disjoint_sustains(m_normalise_disjoint_sustains)
              .consecutive_note_ons_cancel(m_consecutive_note_ons_cancel)
              .parse_per_difficulty_sp(m_parse_per_difficulty_sp);
    return converter.convert(midi);
}
