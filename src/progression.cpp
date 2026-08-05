#include "progression.hpp"

bool hasFinishedPreparations(const ProgressionState& state) {
    return state.wellRepaired &&
           state.logsCollected >= 3 &&
           state.flowersCollected >= 8 &&
           state.toolFound &&
           state.stonesCollected >= 6 &&
           state.herbFound;
}

bool canAdvanceFromDay(int day, const ProgressionState& state) {
    switch (day) {
        case 1: return true;
        case 2: return state.wellRepaired;
        case 3: return state.logsCollected >= 3;
        case 4: return state.flowersCollected >= 8;
        case 5: return state.toolFound;
        case 6: return state.stonesCollected >= 6;
        case 7: return state.herbFound;
        case 8: return hasFinishedPreparations(state);
        case 9: return true;
        default: return false;
    }
}
