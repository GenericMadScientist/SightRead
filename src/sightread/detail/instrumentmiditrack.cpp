#include <stack>

#include "sightread/detail/instrumentmiditrack.hpp"
#include "sightread/detail/parserutil.hpp"

namespace SightRead::Detail {
void NoteOnOffEvents::add_note_on_event(int position, std::uint8_t velocity,
                                        int channel)
{
    m_note_on_events.emplace_back(position, velocity, channel, ++m_last_rank);
}

void NoteOnOffEvents::add_note_off_event(int position, std::uint8_t velocity,
                                         int channel)
{
    m_note_off_events.emplace_back(position, velocity, channel, ++m_last_rank);
}

std::size_t NoteOnOffEvents::on_event_count() const
{
    return m_note_on_events.size();
}

std::vector<NoteEvent>
NoteOnOffEvents::combined_events(bool expand_length_zero_events) const
{
    std::vector<NoteEvent> notes;
    std::map<int, std::stack<NoteToggleEvent, std::vector<NoteToggleEvent>>>
        unmatched_on_events;

    // When m_consecutive_note_ons_cancel is true, we prioritise note off events
    // before note on events at the same time, regardless of whichever one comes
    // first. The exception is when there is no note on event active before the
    // pair, then we want to prioritise the note on event.
    const auto on_event_precedes_off_event
        = [&](const auto& on_event, const auto& off_event) {
              if (on_event.rank >= off_event.rank) {
                  return false;
              }
              if (!m_consecutive_note_ons_cancel) {
                  return true;
              }
              return on_event.position < off_event.position;
          };

    auto on_iter = m_note_on_events.cbegin();
    for (auto off_event : m_note_off_events) {
        for (; on_iter < m_note_on_events.cend()
             && on_event_precedes_off_event(*on_iter, off_event);
             ++on_iter) {
            unmatched_on_events[on_iter->channel].push(*on_iter);
        }

        auto& channel_stack = unmatched_on_events[off_event.channel];
        if (channel_stack.empty()) {
            if (!m_consecutive_note_ons_cancel
                || on_iter == m_note_on_events.cend()
                || on_iter->position > off_event.position) {
                continue;
            }
            channel_stack.push(*on_iter);
            ++on_iter;
        }

        const auto start = channel_stack.top().position;
        const auto velocity = channel_stack.top().velocity;
        channel_stack.pop();
        if (m_consecutive_note_ons_cancel) {
            channel_stack = {};
        }
        auto end = off_event.position;
        if (start == end && expand_length_zero_events) {
            ++end;
        }
        notes.emplace_back(start, end - start, velocity);
    }

    return notes;
}

std::vector<SightRead::Solo>
NoteOnOffEvents::track_solos(const std::vector<SightRead::Note>& notes,
                             SightRead::TrackType track_type) const
{
    std::vector<int> solo_ons;
    std::vector<int> solo_offs;
    solo_ons.reserve(m_note_on_events.size());
    for (const auto& event : m_note_on_events) {
        solo_ons.push_back(event.position);
    }
    solo_offs.reserve(m_note_off_events.size());
    for (const auto& event : m_note_off_events) {
        solo_offs.push_back(event.position);
    }

    return SightRead::Detail::form_solo_vector(
        solo_ons, solo_offs, notes, track_type,
        SightRead::SoloParsingBehaviour::PreferEarlierStarts, true);
}

IntervalSet<int> NoteOnOffEvents::interval_set() const
{
    std::vector<std::tuple<int, int>> intervals;
    for (auto event : combined_events(true)) {
        intervals.emplace_back(event.position, event.position + event.length);
    }

    return {std::move(intervals)};
}

bool InstrumentMidiTrack::should_use_solos_for_sp() const
{
    const auto solo_iter = note_events.find(SOLO_KEY);
    if (solo_iter == note_events.cend()
        || solo_iter->second.on_event_count() <= 1) {
        return false;
    }

    const auto sp_iter = note_events.find(SP_KEY);
    return sp_iter == note_events.cend()
        || sp_iter->second.on_event_count() == 0;
}

NoteOnOffEvents InstrumentMidiTrack::solo_events() const
{
    if (should_use_solos_for_sp()) {
        return {consecutive_note_ons_cancel};
    }
    return events_with_key(SOLO_KEY);
}

NoteOnOffEvents InstrumentMidiTrack::sp_events() const
{
    if (should_use_solos_for_sp()) {
        return events_with_key(SOLO_KEY);
    }
    return events_with_key(SP_KEY);
}

bool InstrumentMidiTrack::has_tom_markers() const
{
    constexpr std::array<std::uint8_t, 3> TOM_KEYS {110, 111, 112};

    return std::ranges::any_of(
        TOM_KEYS, [&](auto key) { return note_events.contains(key); });
}

NoteOnOffEvents InstrumentMidiTrack::events_with_key(std::uint8_t key) const
{
    const auto iter = note_events.find(key);
    if (iter == note_events.cend()) {
        return {consecutive_note_ons_cancel};
    }
    return iter->second;
}

std::vector<SightRead::StarPower> InstrumentMidiTrack::sp_phrases() const
{
    const auto combined_events = sp_events().combined_events();

    std::vector<SightRead::StarPower> sp_phrases;
    sp_phrases.reserve(combined_events.size());
    for (const auto& event : combined_events) {
        sp_phrases.push_back({.position = SightRead::Tick {event.position},
                              .length = SightRead::Tick {event.length}});
    }

    return sp_phrases;
}

std::vector<SightRead::StarPower>
InstrumentMidiTrack::sp_phrases(SightRead::Difficulty difficulty) const
{
    const std::map<SightRead::Difficulty, std::uint8_t> SP_KEYS {
        {SightRead::Difficulty::Expert, 103},
        {SightRead::Difficulty::Hard, 91},
        {SightRead::Difficulty::Medium, 79},
        {SightRead::Difficulty::Easy, 67}};

    const auto combined_events
        = events_with_key(SP_KEYS.at(difficulty)).combined_events();

    std::vector<SightRead::StarPower> sp_phrases;
    sp_phrases.reserve(combined_events.size());
    for (const auto& event : combined_events) {
        sp_phrases.push_back({.position = SightRead::Tick {event.position},
                              .length = SightRead::Tick {event.length}});
    }

    return sp_phrases;
}

std::vector<SightRead::Solo>
InstrumentMidiTrack::solos(const std::vector<SightRead::Note>& notes,
                           SightRead::TrackType track_type,
                           bool permit_solos) const
{
    if (!permit_solos) {
        return {};
    }

    return solo_events().track_solos(notes, track_type);
}

void InstrumentMidiTrack::add_note_off_event(std::uint8_t key,
                                             std::uint8_t velocity, int channel,
                                             int time)
{
    auto [it, _] = note_events.insert({key, {consecutive_note_ons_cancel}});
    it->second.add_note_off_event(time, velocity, channel);
}

void InstrumentMidiTrack::add_note_on_event(std::uint8_t key,
                                            std::uint8_t velocity, int channel,
                                            int time)
{
    // Velocity 0 Note On events are counted as Note Off events.
    auto [it, _] = note_events.insert({key, {consecutive_note_ons_cancel}});
    if (velocity == 0) {
        it->second.add_note_off_event(time, velocity, channel);
    } else {
        it->second.add_note_on_event(time, velocity, channel);
    }
}

DrumTrackType
InstrumentMidiTrack::drum_track_type(const SightRead::Metadata& metadata) const
{
    constexpr int FIVE_LANE_GREEN_KEY = 101;

    if (metadata.pro_drums) {
        return DrumTrackType::FourLanePro;
    }
    if (metadata.five_lane_drums) {
        return DrumTrackType::FiveLane;
    }
    if (has_tom_markers()) {
        return DrumTrackType::FourLanePro;
    }
    if (note_events.contains(FIVE_LANE_GREEN_KEY)) {
        return DrumTrackType::FiveLane;
    }
    return DrumTrackType::FourLane;
}

std::map<SightRead::Difficulty, IntervalSet<int>>
InstrumentMidiTrack::tap_sysex_events() const
{
    std::map<SightRead::Difficulty, IntervalSet<int>> tap_events;
    for (const auto& [diff, tap_ons] : tap_on_sysex_events) {
        if (!tap_off_sysex_events.contains(diff)) {
            throw SightRead::ParseError("No tap Note Off events");
        }
        const auto& tap_offs = tap_off_sysex_events.at(diff);
        tap_events.emplace(diff, combine_note_on_off_events(tap_ons, tap_offs));
    }

    return tap_events;
}

std::vector<std::tuple<int, int>> combine_note_on_off_events(
    const std::vector<SightRead::Detail::MidiEventPosition>& on_events,
    const std::vector<SightRead::Detail::MidiEventPosition>& off_events,
    bool expand_length_zero_events)
{
    std::vector<std::tuple<int, int>> ranges;
    std::stack<SightRead::Detail::MidiEventPosition,
               std::vector<SightRead::Detail::MidiEventPosition>>
        unmatched_on_events;

    auto on_iter = on_events.cbegin();
    for (auto off_event : off_events) {
        for (; on_iter < on_events.cend()
             && on_iter->order_position < off_event.order_position;
             ++on_iter) {
            unmatched_on_events.push(*on_iter);
        }

        if (unmatched_on_events.empty()) {
            continue;
        }

        const auto start = unmatched_on_events.top().tick_position;
        unmatched_on_events.pop();
        auto end = off_event.tick_position;
        if (start == end && expand_length_zero_events) {
            ++end;
        }
        ranges.emplace_back(start, end);
    }

    return ranges;
}
}
