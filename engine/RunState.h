#pragma once

#include <cstddef>

namespace ECSEngine {

inline constexpr int kStartingLives = 3;

// Progress that has to outlive a single scene. main.cpp owns one and every level scene gets
// the same shared_ptr, because a scene's entities are gone once it is popped.
// Systems only set the flags. LevelFlowSystem acts on them at the end of the frame.
struct RunState {
    std::size_t level = 0;       // index into the platformer's level table
    int lives = kStartingLives;  // lost on spikes or an enemy's side, carried between levels
    bool levelComplete = false;  // the player finished the level
    bool outOfLives = false;     // the player has no lives left

    // back to the first level, called when a new game starts
    void StartRun() {
        level = 0;
        lives = kStartingLives;
        StartLevel();
    }

    // clears the per-level flags, called whenever a level scene is built
    void StartLevel() {
        levelComplete = false;
        outOfLives = false;
    }
};

}  // namespace ECSEngine
