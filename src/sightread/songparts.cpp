#include <algorithm>
#include <cstdlib>
#include <map>
#include <stdexcept>
#include <tuple>

#include "sightread/detail/intervalset.hpp"
#include "sightread/songparts.hpp"

namespace {
std::vector<SightRead::Note>
combined_notes(std::vector<SightRead::Note>::const_iterator begin,
               std::vector<SightRead::Note>::const_iterator end,
               bool combine_across_colours)
{
    if (combine_across_colours) {
        SightRead::Note note = *begin;
        for (auto it = std::next(begin); it < end; ++it) {
            for (auto i = 0U; i < note.lengths.size(); ++i) {
                note.lengths.at(i)
                    = std::max(note.lengths.at(i), it->lengths.at(i));
            }
        }
        return {note};
    }

    std::vector<int> inserted_colours;
    std::vector<SightRead::Note> notes;
    for (auto it = begin; it < end; ++it) {
        const auto colours = it->colours();
        if (std::ranges::find(inserted_colours, colours)
            == std::ranges::end(inserted_colours)) {
            notes.push_back(*it);
            inserted_colours.push_back(colours);
        }
    }

    return notes;
}

bool is_chord(const SightRead::Note& note)
{
    const auto count
        = std::ranges::count_if(note.lengths, [](const auto length) {
              return length != SightRead::Tick {-1};
          });
    return count >= 2;
}
}

namespace SightRead {
std::set<Instrument> all_instruments()
{
    return {SightRead::Instrument::Guitar,
            SightRead::Instrument::GuitarCoop,
            SightRead::Instrument::Bass,
            SightRead::Instrument::Rhythm,
            SightRead::Instrument::Keys,
            SightRead::Instrument::GHLGuitar,
            SightRead::Instrument::GHLBass,
            SightRead::Instrument::GHLRhythm,
            SightRead::Instrument::GHLGuitarCoop,
            SightRead::Instrument::GHLKeys,
            SightRead::Instrument::Drums,
            SightRead::Instrument::FortniteGuitar,
            SightRead::Instrument::FortniteBass,
            SightRead::Instrument::FortniteDrums,
            SightRead::Instrument::FortniteVocals,
            SightRead::Instrument::FortniteProGuitar,
            SightRead::Instrument::FortniteProBass};
}
}

int SightRead::Note::open_index() const
{
    if ((flags & FLAGS_FIVE_FRET_GUITAR) != 0U) {
        return FIVE_FRET_OPEN;
    }
    if ((flags & FLAGS_SIX_FRET_GUITAR) != 0U) {
        return SIX_FRET_OPEN;
    }
    return -1;
}

int SightRead::Note::colours() const
{
    auto colour_flags = 0;
    for (auto i = 0U; i < lengths.size(); ++i) {
        if (lengths.at(i) != SightRead::Tick {-1}) {
            colour_flags |= 1 << i;
        }
    }
    return colour_flags;
}

void SightRead::Note::merge_non_opens_into_open()
{
    const auto index = open_index();
    if (index == -1) {
        return;
    }
    const auto open_length = lengths.at(static_cast<unsigned int>(index));
    if (open_length == SightRead::Tick {-1}) {
        return;
    }
    for (auto i = 0U; i < lengths.size(); ++i) {
        if (static_cast<int>(i) != index && lengths.at(i) == open_length) {
            lengths.at(i) = SightRead::Tick {-1};
        }
    }
}

void SightRead::Note::disable_cymbals()
{
    flags = static_cast<NoteFlags>(flags & ~FLAGS_CYMBAL);
}

void SightRead::Note::disable_dynamics()
{
    flags = static_cast<NoteFlags>(flags & ~(FLAGS_GHOST | FLAGS_ACCENT));
}

bool SightRead::Note::is_kick_note() const
{
    return ((flags & FLAGS_DRUMS) != 0U)
        && (lengths.at(DRUM_KICK) != SightRead::Tick {-1}
            || lengths.at(DRUM_DOUBLE_KICK) != SightRead::Tick {-1});
}

bool SightRead::Note::is_skipped_kick(
    const SightRead::DrumSettings& settings) const
{
    if (!is_kick_note()) {
        return false;
    }
    if (lengths.at(DRUM_KICK) != SightRead::Tick {-1}) {
        return settings.disable_kick;
    }
    return !settings.enable_double_kick;
}

void SightRead::NoteTrack::compute_base_score_ticks()
{
    constexpr int BASE_SUSTAIN_DENSITY = 25;

    SightRead::Tick total_ticks {0};
    for (const auto& note : m_notes) {
        std::vector<SightRead::Tick> constituent_lengths;
        for (auto length : note.lengths) {
            if (length != SightRead::Tick {-1}) {
                constituent_lengths.push_back(length);
            }
        }
        std::ranges::sort(constituent_lengths);
        if (constituent_lengths.front() == constituent_lengths.back()) {
            total_ticks += constituent_lengths.front();
        } else {
            for (auto length : constituent_lengths) {
                total_ticks += length;
            }
        }
    }

    const auto resolution = m_global_data->resolution();
    m_base_score_ticks
        = (total_ticks.value() * BASE_SUSTAIN_DENSITY + resolution - 1)
        / resolution;
}

void SightRead::NoteTrack::merge_same_time_notes()
{
    const auto combine_across_colours = m_track_type != TrackType::Drums
        && m_track_type != TrackType::FortniteFestival;

    std::vector<Note> notes;
    for (auto p = m_notes.cbegin(); p < m_notes.cend();) {
        const auto q
            = std::find_if_not(p, m_notes.cend(), [=](const auto& note) {
                  return note.position == p->position;
              });
        const auto new_notes = combined_notes(p, q, combine_across_colours);
        notes.insert(notes.end(), new_notes.cbegin(), new_notes.cend());
        p = q;
    }
    m_notes = std::move(notes);
}

void SightRead::NoteTrack::fix_note_overlaps()
{
    std::map<std::size_t, std::vector<Note>::iterator>
        previous_note_with_colour;

    for (auto it = m_notes.begin(); it != m_notes.end(); ++it) {
        for (auto i = 0U; i < it->lengths.size(); ++i) {
            auto& current_note_length = it->lengths.at(i);
            if (current_note_length == SightRead::Tick {-1}) {
                continue;
            }

            auto previous_note_iter = previous_note_with_colour.find(i);
            if (previous_note_iter != previous_note_with_colour.end()) {
                const auto previous_note_position
                    = previous_note_iter->second->position;
                auto& previous_note_length
                    = previous_note_iter->second->lengths.at(i);
                const auto previous_end
                    = previous_note_position + previous_note_length;

                current_note_length = std::max(current_note_length,
                                               previous_end - it->position);
                if (previous_end > it->position) {
                    previous_note_length
                        = it->position - previous_note_position;
                }
            }

            previous_note_with_colour.insert_or_assign(i, it);
        }
    }
}

void SightRead::NoteTrack::add_hopos(SightRead::Tick max_hopo_gap,
                                     bool is_rb3_keytar)
{
    if (m_track_type == TrackType::Drums) {
        return;
    }

    const auto force_hopo = [](auto& note) {
        note.flags = static_cast<NoteFlags>(note.flags | FLAGS_HOPO);
    };

    for (auto i = 0U; i < m_notes.size(); ++i) {
        if ((m_notes.at(i).flags & FLAGS_TAP) != 0U) {
            continue;
        }
        if ((m_notes.at(i).flags & FLAGS_FORCE_HOPO) != 0U) {
            force_hopo(m_notes.at(i));
            continue;
        }
        if ((m_notes.at(i).flags & FLAGS_FORCE_STRUM) != 0U) {
            continue;
        }

        bool is_hopo = (m_notes.at(i).flags & FLAGS_FORCE_FLIP) != 0U;
        if (i != 0U) {
            const auto note_gap
                = m_notes.at(i).position - m_notes.at(i - 1).position;
            // RB3 keytar makes chords into HOPOs so long as they're near the
            // previous note and the previous note's frets are not a superset of
            // the current note's frets.
            if ((!is_chord(m_notes.at(i)) || is_rb3_keytar)
                && m_notes.at(i).colours() != m_notes.at(i - 1).colours()
                && (((m_notes.at(i).colours() & m_notes.at(i - 1).colours())
                     != m_notes.at(i).colours())
                    || !m_global_data->is_from_midi())
                && note_gap <= max_hopo_gap) {
                is_hopo = !is_hopo;
            }
        }
        if (is_hopo) {
            force_hopo(m_notes.at(i));
        }
    }
}

SightRead::NoteTrack::NoteTrack(std::vector<Note> notes, TrackType track_type,
                                std::shared_ptr<SongGlobalData> global_data,
                                bool allow_open_chords, bool is_rb3_keytar,
                                SightRead::Tick max_hopo_gap)
    : m_notes {std::move(notes)}
    , m_track_type {track_type}
    , m_global_data {std::move(global_data)}
    , m_base_score_ticks {0}
{
    if (m_global_data == nullptr) {
        throw std::runtime_error("Non-null global data required");
    }

    std::ranges::stable_sort(m_notes, {},
                             [](const auto& x) { return x.position; });

    merge_same_time_notes();
    fix_note_overlaps();
    compute_base_score_ticks();

    // We handle open note merging at the end because in v23 the removed
    // notes still affect the base score.
    if (!allow_open_chords) {
        for (auto& note : m_notes) {
            note.merge_non_opens_into_open();
        }
    }

    add_hopos(max_hopo_gap, is_rb3_keytar);
}

void SightRead::NoteTrack::generate_drum_fills(
    const SightRead::TempoMap& tempo_map)
{
    const SightRead::Second FILL_DELAY {0.25};
    const SightRead::Measure FILL_GAP {4.0};

    if (m_notes.empty()) {
        return;
    }

    std::vector<std::tuple<SightRead::Second, SightRead::Tick>> note_times;
    for (const auto& n : m_notes) {
        const auto seconds = tempo_map.to_seconds(n.position);
        note_times.emplace_back(seconds, n.position);
    }
    const auto final_note_s = tempo_map.to_seconds(m_notes.back().position);
    const auto measure_bound = tempo_map.to_measures(final_note_s + FILL_DELAY);
    SightRead::Measure m {1.0};
    while (m <= measure_bound) {
        const auto fill_seconds = tempo_map.to_seconds(m);
        const auto measure_ticks = tempo_map.to_ticks(tempo_map.to_beats(m));
        bool exists_close_note = false;
        SightRead::Tick close_note_position {0};
        for (const auto& [s, pos] : note_times) {
            const auto s_diff = s - fill_seconds;
            if (s_diff > FILL_DELAY) {
                break;
            }
            if (s_diff + FILL_DELAY < SightRead::Second {0}) {
                continue;
            }
            if (!exists_close_note) {
                exists_close_note = true;
                close_note_position = pos;
            } else if (std::abs((measure_ticks - pos).value()) <= std::abs(
                           (measure_ticks - close_note_position).value())) {
                close_note_position = pos;
            }
        }
        if (!exists_close_note) {
            m += SightRead::Measure(1.0);
            continue;
        }
        const auto m_seconds = tempo_map.to_seconds(m);
        const auto prev_m_seconds
            = tempo_map.to_seconds(m - SightRead::Measure(1.0));
        const auto mid_m_seconds = (m_seconds + prev_m_seconds) * 0.5;
        const auto fill_start = tempo_map.to_ticks(mid_m_seconds);
        m_drum_fills.push_back(DrumFill {.position = fill_start,
                                         .length = measure_ticks - fill_start});
        m += FILL_GAP;
    }
}

void SightRead::NoteTrack::disable_cymbals()
{
    for (auto& n : m_notes) {
        n.disable_cymbals();
    }
}

void SightRead::NoteTrack::disable_dynamics()
{
    for (auto& n : m_notes) {
        n.disable_dynamics();
    }
}

void SightRead::NoteTrack::sp_phrases(
    std::vector<SightRead::StarPower> sp_phrases)
{
    const auto phrase_position = [](const auto& sp) { return sp.position; };

    std::ranges::stable_sort(sp_phrases, {}, phrase_position);
    const auto [begin, end]
        = std::ranges::unique(sp_phrases, {}, phrase_position);
    sp_phrases.erase(begin, end);

    for (auto i = 0U; i + 1 < sp_phrases.size(); ++i) {
        auto& current_phrase = sp_phrases.at(i);
        auto& next_phrase = sp_phrases.at(i + 1);
        const auto distance_to_next_phrase
            = next_phrase.position - current_phrase.position;
        next_phrase.length
            = std::max(next_phrase.length,
                       current_phrase.length - distance_to_next_phrase);
        current_phrase.length
            = std::min(current_phrase.length, distance_to_next_phrase);
    }
    m_sp_phrases = std::move(sp_phrases);
}

std::vector<SightRead::Solo>
SightRead::NoteTrack::solos(const SightRead::DrumSettings& drum_settings) const
{
    constexpr int SOLO_NOTE_VALUE = 100;

    if (m_track_type != TrackType::Drums) {
        return m_solos;
    }
    auto solos = m_solos;
    auto p = m_notes.cbegin();
    auto q = solos.begin();
    while (p < m_notes.cend() && q < solos.end()) {
        if (p->position < q->start) {
            ++p;
            continue;
        }
        if (p->position > q->end) {
            ++q;
            continue;
        }
        if (p->is_skipped_kick(drum_settings)) {
            q->value -= SOLO_NOTE_VALUE;
        }
        ++p;
    }
    std::erase_if(solos, [](const auto& solo) { return solo.value == 0; });
    return solos;
}

void SightRead::NoteTrack::solos(std::vector<Solo> solos)
{
    std::ranges::stable_sort(solos, {}, [](const auto& x) { return x.start; });
    m_solos = std::move(solos);
}

int SightRead::NoteTrack::base_score(
    SightRead::DrumSettings drum_settings) const
{
    constexpr int BASE_NOTE_VALUE = 50;
    constexpr int CYMBAL_NOTE_VALUE = 65;
    constexpr auto DYNAMICS_FLAGS
        = SightRead::FLAGS_ACCENT | SightRead::FLAGS_GHOST;

    auto cymbal_count = 0;
    auto other_note_count = 0;
    for (const auto& note : m_notes) {
        if (note.is_skipped_kick(drum_settings)) {
            continue;
        }
        for (auto l : note.lengths) {
            if (l != SightRead::Tick {-1}) {
                auto base_score_multiplier = 1;
                if (drum_settings.pro_drums
                    && ((note.flags & DYNAMICS_FLAGS) != 0U)) {
                    base_score_multiplier = 2;
                }
                if (drum_settings.pro_drums
                    && (note.flags & SightRead::FLAGS_CYMBAL) != 0U) {
                    cymbal_count += base_score_multiplier;
                } else {
                    other_note_count += base_score_multiplier;
                }
            }
        }
    }

    return CYMBAL_NOTE_VALUE * cymbal_count + BASE_NOTE_VALUE * other_note_count
        + m_base_score_ticks;
}

void SightRead::NoteTrack::disco_flips(
    const std::vector<DiscoFlip>& disco_flips)
{
    std::vector<std::tuple<SightRead::Tick, SightRead::Tick>> flips;
    flips.reserve(disco_flips.size());
    for (const auto& flip : disco_flips) {
        flips.emplace_back(flip.position, flip.position + flip.length);
    }
    const IntervalSet<SightRead::Tick> flip_intervals {std::move(flips)};

    for (auto& note : m_notes) {
        note.flags = static_cast<SightRead::NoteFlags>(
            note.flags & ~SightRead::FLAGS_DISCO);
        if ((note.flags & SightRead::FLAGS_DRUMS) == 0) {
            continue;
        }
        if (!flip_intervals.contains(note.position)) {
            continue;
        }

        if ((note.lengths.at(SightRead::DRUM_RED) != SightRead::Tick {-1})
            || (note.lengths.at(SightRead::DRUM_YELLOW)
                != SightRead::Tick {-1})) {
            note.flags = static_cast<SightRead::NoteFlags>(
                note.flags | SightRead::FLAGS_DISCO);
        }
    }
}

void SightRead::NoteTrack::apply_disco_flips()
{
    for (auto& note : m_notes) {
        if ((note.flags & SightRead::FLAGS_DISCO) == 0) {
            continue;
        }

        if (note.lengths.at(SightRead::DRUM_RED) != SightRead::Tick {-1}) {
            note.lengths.at(SightRead::DRUM_RED) = SightRead::Tick {-1};
            note.lengths.at(SightRead::DRUM_YELLOW) = SightRead::Tick {0};
            note.flags = static_cast<SightRead::NoteFlags>(
                note.flags | SightRead::FLAGS_CYMBAL);
        } else if (note.lengths.at(SightRead::DRUM_YELLOW)
                   != SightRead::Tick {-1}) {
            note.lengths.at(SightRead::DRUM_RED) = SightRead::Tick {0};
            note.lengths.at(SightRead::DRUM_YELLOW) = SightRead::Tick {-1};
            note.flags = static_cast<SightRead::NoteFlags>(
                note.flags & ~SightRead::FLAGS_CYMBAL);
        }
        note.flags = static_cast<SightRead::NoteFlags>(
            note.flags & ~SightRead::FLAGS_DISCO);
    }
}

void SightRead::NoteTrack::flam_markers(
    const std::vector<FlamMarker>& flam_markers)
{
    std::vector<std::tuple<SightRead::Tick, SightRead::Tick>> flams;
    flams.reserve(flam_markers.size());
    for (const auto& flam : flam_markers) {
        flams.emplace_back(flam.position, flam.position + flam.length);
    }
    const IntervalSet<SightRead::Tick> flam_intervals {std::move(flams)};

    for (auto& note : m_notes) {
        note.flags = static_cast<SightRead::NoteFlags>(
            note.flags & ~SightRead::FLAGS_FLAM);
        if ((note.flags & SightRead::FLAGS_DRUMS) == 0) {
            continue;
        }
        if (!flam_intervals.contains(note.position)) {
            continue;
        }

        note.flags = static_cast<SightRead::NoteFlags>(note.flags
                                                       | SightRead::FLAGS_FLAM);
    }
}

void SightRead::NoteTrack::apply_flam_markers()
{
    constexpr auto FLAM_SWAP_LOOKUP
        = std::array {std::tuple {SightRead::DRUM_RED, SightRead::DRUM_YELLOW},
                      std::tuple {SightRead::DRUM_YELLOW, SightRead::DRUM_BLUE},
                      std::tuple {SightRead::DRUM_BLUE, SightRead::DRUM_GREEN},
                      std::tuple {SightRead::DRUM_GREEN, SightRead::DRUM_BLUE}};

    std::vector<SightRead::Note> new_notes;
    auto next_pos_it = m_notes.begin();
    for (auto it = m_notes.begin(); it < m_notes.end(); it = next_pos_it) {
        if (((it->flags & SightRead::FLAGS_DRUMS) == 0) || it->is_kick_note()) {
            next_pos_it = std::next(it);
            continue;
        }
        next_pos_it
            = std::find_if_not(it, m_notes.end(), [=](const auto& note) {
                  return note.position == it->position;
              });
        if (std::count_if(it, next_pos_it,
                          [](const auto& note) { return !note.is_kick_note(); })
            > 1) {
            continue;
        }
        if ((it->flags & SightRead::FLAGS_FLAM) == 0) {
            continue;
        }

        auto new_note = *it;
        for (const auto& [orig_col, new_col] : FLAM_SWAP_LOOKUP) {
            if (new_note.lengths.at(orig_col) != SightRead::Tick {-1}) {
                std::swap(new_note.lengths.at(orig_col),
                          new_note.lengths.at(new_col));
                break;
            }
        }
        new_notes.push_back(new_note);
    }

    m_notes.insert(m_notes.end(), new_notes.cbegin(), new_notes.cend());

    for (auto& note : m_notes) {
        note.flags = static_cast<SightRead::NoteFlags>(
            note.flags & ~SightRead::FLAGS_FLAM);
    }

    std::ranges::sort(m_notes, [](const auto& x, const auto& y) {
        return std::tuple {x.position, x.colours()}
        < std::tuple {y.position, y.colours()};
    });
}

void SightRead::NoteTrack::normalise_disjoint_sustains()
{
    for (auto i = 0U; i < m_notes.size(); ++i) {
        auto& note = m_notes.at(i);
        auto normalised_length = *std::ranges::max_element(note.lengths);
        for (auto l : note.lengths) {
            if (l > SightRead::Tick {0}) {
                normalised_length = std::min(normalised_length, l);
            }
        }
        if (i + 1 < m_notes.size()) {
            normalised_length = std::min(
                normalised_length, m_notes.at(i + 1).position - note.position);
        }
        for (auto& l : note.lengths) {
            if (l != SightRead::Tick {-1}) {
                l = normalised_length;
            }
        }
    }
}
