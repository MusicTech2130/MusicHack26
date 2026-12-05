#pragma once

#include <array>
#include <cstddef>

namespace flute
{
struct Control
{
    const char* id;
    const char* label;
};

inline constexpr std::size_t maxControls = 5;

struct Preset
{
    const char* name;
    std::array<int, maxControls> values;
};

struct Section
{
    const char* name;
    std::size_t controlCount;
    std::array<Control, maxControls> controls;
    std::array<Preset, 4> presets;
};

inline constexpr Section sections[] {
    { "Envelope", 4, {{{ "attack", "Attack" }, { "decay", "Decay" },
                       { "sustain", "Sustain" }, { "release", "Release" }}},
      {{{ "Natural", { 20, 35, 75, 30 }}, { "Soft attack", { 65, 35, 80, 45 }},
        { "Staccato", { 4, 15, 25, 8 }}, { "Sustained", { 30, 30, 95, 65 }}}} },
    { "Mouth settings", 4, {{{ "pressure", "Pressure" }, { "aperture", "Aperture" },
                             { "angle", "Angle" }, { "breath", "Breath" }}},
      {{{ "Natural", { 55, 40, 50, 25 }}, { "Breathy", { 35, 70, 45, 80 }},
        { "Focused", { 70, 25, 50, 10 }}, { "Overblown", { 95, 35, 70, 40 }}}} },
    { "Space settings", 5, {{{ "roomSize", "Size" }, { "reverbDecay", "Decay" },
                             { "damping", "Damping" }, { "dry", "Dry" }, { "wet", "Wet" }}},
      {{{ "Studio", { 45, 60, 35, 84, 18 }}, { "Dry", { 0, 0, 50, 100, 0 }},
        { "Chamber", { 50, 50, 45, 74, 28 }}, { "Concert hall", { 90, 85, 25, 64, 39 }}}} }
};
}
