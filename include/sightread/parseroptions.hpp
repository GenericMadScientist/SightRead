#ifndef SIGHTREAD_PARSEROPTIONS_HPP
#define SIGHTREAD_PARSEROPTIONS_HPP

#include <set>

#include "sightread/soloparsingbehaviour.hpp"
#include "sightread/songparts.hpp"

namespace SightRead {
// Parser options to be tweaked per game. The default is Clone Hero v1.1 parsing
// behaviour.
struct ParserOptions {
    // Instruments accepted by the game.
    std::set<SightRead::Instrument> permitted_instruments {
        SightRead::all_instruments()};
    // For games with open chords (Clone Hero v1.1 and YARG).
    bool allow_open_chords = true;
    // Chart parsing behaviour for solos.
    // - NoSolos: no solos (e.g. Guitar Hero 1)
    // - PreferEarlierStarts: when solos overlap, prefer starting earlier (Clone
    //   Hero v1.0 and YARG)
    // - PreferLaterStarts: when solos overlap, prefer starting later (Clone
    //   Hero v1.1)
    SightRead::SoloParsingBehaviour chart_solo_parsing_behaviour
        = SightRead::SoloParsingBehaviour::PreferLaterStarts;
    // For games that parse solos from midis.
    bool midi_permit_solos = true;
    // For games that use the sustain_cutoff_threshold .ini tag when parsing
    // midis.
    bool midi_use_sustain_cutoff_threshold = true;
    // For games that normalise disjoint sustains (e.g. Harmonix Guitar Hero).
    bool midi_normalise_disjoint_sustains = false;
    // For games where consecutive Note On events on the same fret cause the
    // earlier one to be cancelled (e.g. Harmonix Guitar Hero).
    bool midi_consecutive_note_ons_cancel = false;
    // For games where SP in midi files is a different key for each difficulty
    // (Harmonix Guitar Hero).
    bool midi_parse_per_difficulty_sp = false;
    // For games where nearby notes in midi files are combined into chords
    // (Harmonix games in general).
    bool midi_snap_chords = false;
    // For games where, on Keys, chords are automatically HOPOs if they are
    // close enough to the note before (Rock Band 3).
    bool midi_automatic_hopo_chords_on_keys = false;
};
};

#endif
