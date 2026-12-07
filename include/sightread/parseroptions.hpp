#ifndef SIGHTREAD_PARSEROPTIONS_HPP
#define SIGHTREAD_PARSEROPTIONS_HPP

#include <set>

#include "sightread/soloparsingbehaviour.hpp"
#include "sightread/songparts.hpp"

namespace SightRead {
struct ParserOptions {
    std::set<SightRead::Instrument> permitted_instruments {
        SightRead::all_instruments()};
    bool allow_open_chords = true;
    SightRead::SoloParsingBehaviour chart_solo_parsing_behaviour
        = SightRead::SoloParsingBehaviour::PreferLaterStarts;
    bool midi_permit_solos = true;
    bool midi_use_sustain_cutoff_threshold = true;
    bool midi_normalise_disjoint_sustains = false;
    bool midi_consecutive_note_ons_cancel = false;
    bool midi_parse_per_difficulty_sp = false;
};
};

#endif
