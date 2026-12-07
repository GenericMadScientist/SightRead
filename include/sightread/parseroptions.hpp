#ifndef SIGHTREAD_PARSEROPTIONS_HPP
#define SIGHTREAD_PARSEROPTIONS_HPP

#include <set>

#include "sightread/songparts.hpp"

namespace SightRead {
struct ParserOptions {
    std::set<SightRead::Instrument> permitted_instruments {
        SightRead::all_instruments()};
    bool permit_solos = true;
    bool allow_open_chords = true;
    bool use_sustain_cutoff_threshold = true;
    bool normalise_disjoint_sustains = false;
    bool consecutive_note_ons_cancel = false;
    bool parse_per_difficulty_sp = false;
};
};

#endif
