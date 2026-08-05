#pragma once

// Pure quest-completion state. It deliberately has no SDL/OpenGL dependency so
// the game flow can be verified by the core test target.
struct ProgressionState {
    bool wellRepaired = false;
    int logsCollected = 0;
    int flowersCollected = 0;
    int stonesCollected = 0;
    bool toolFound = false;
    bool herbFound = false;
};

// Whether the player has completed the requirement needed to sleep/advance
// from a day. Day 9 is handled by the ending state rather than advancing.
bool canAdvanceFromDay(int day, const ProgressionState& state);

// Day 8 is deliberately explicit: preparations mean completing every prior
// resource/flag objective, not simply returning to the cabin.
bool hasFinishedPreparations(const ProgressionState& state);
