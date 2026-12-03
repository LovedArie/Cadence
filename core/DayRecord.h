#pragma once

#include <optional>
#include <string>
#include <vector>

namespace cadence {

enum class Flow { None, Spotting, Light, Medium, Heavy };
enum class Mucus { None, Dry, Sticky, Creamy, Watery, EggWhite };
enum class LhTest { None, Negative, Positive };
/// Her answer to "new period, or bleeding between periods?" (§8.8.1).
enum class StartAnswer { Unanswered, NewPeriod, BetweenPeriods };

/// Light, medium or heavy flow. Spotting never counts (§8.8.1).
inline bool isBleeding(Flow flow)
{
    return flow == Flow::Light || flow == Flow::Medium || flow == Flow::Heavy;
}

/// One date's log. Everything is optional; an empty record is not stored.
struct DayRecord {
    Flow flow = Flow::None;
    bool soak = false; ///< soaked through a pad or tampon in under 2 hours
    StartAnswer startsPeriod = StartAnswer::Unanswered;
    std::vector<std::string> pain;
    std::vector<std::string> feel;
    std::vector<std::string> body;
    Mucus mucus = Mucus::None;
    std::optional<double> temp; ///< waking temperature, °C
    bool tempOff = false;       ///< disturbed reading: illness, alcohol, poor sleep
    LhTest lh = LhTest::None;
    bool sex = false;
    std::string note;
    std::vector<std::string> tags;
    bool isPrivate = false; ///< never leaves the phone in any shared layer

    bool isEmpty() const
    {
        return flow == Flow::None && !soak && startsPeriod == StartAnswer::Unanswered
               && pain.empty() && feel.empty() && body.empty() && mucus == Mucus::None
               && !temp && !tempOff && lh == LhTest::None && !sex && note.empty()
               && tags.empty() && !isPrivate;
    }

    /// Pain, body signs and feelings in one list (patterns treat them alike).
    std::vector<std::string> signs() const
    {
        std::vector<std::string> all = pain;
        all.insert(all.end(), body.begin(), body.end());
        all.insert(all.end(), feel.begin(), feel.end());
        return all;
    }
};

/// The loggable signs, in the order the log sheet shows them.
/// Feelings: good poles from Pierson 2021's mood pairs, hard ones from the
/// DRSP diary (docs/research/similar-apps.md §4.1).
struct SignInfo {
    const char *id;
    const char *label;
};
inline constexpr SignInfo kPainSigns[] = {
    {"cramps", "Cramps"}, {"headache", "Headache"}, {"back", "Back pain"},
    {"tender", "Tender breasts"}};
inline constexpr SignInfo kBodySigns[] = {
    {"bloating", "Bloating"}, {"tired", "Tired"},       {"acne", "Acne"},
    {"cravings", "Cravings"}, {"sleep", "Poor sleep"},  {"nausea", "Nausea"}};
inline constexpr SignInfo kFeelSigns[] = {
    {"calm", "Calm"},         {"happy", "Happy"},         {"energetic", "Energetic"},
    {"focused", "Focused"},   {"low", "Low mood"},        {"anxious", "Anxious"},
    {"irritable", "Irritable"}, {"sensitive", "Sensitive"}, {"overwhelmed", "Overwhelmed"}};

/// "Cramps" for "cramps"; the id itself when unknown.
std::string signLabel(const std::string &id);

} // namespace cadence
