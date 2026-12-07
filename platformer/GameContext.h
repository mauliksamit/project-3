#pragma once

#include <array>
#include <memory>
#include <string>
#include <vector>

#include "Game.h"
#include "RunState.h"
#include "SpriteManager.h"

inline constexpr unsigned int kWindowWidth = 1024;
inline constexpr unsigned int kWindowHeight = 768;
inline constexpr float kTile = 64.0f;

// size of the banner images made by tools/make_banners.py
inline constexpr float kBannerWidth = 768.0f;
inline constexpr float kBannerHeight = 192.0f;

// Sprites every scene uses. They're registered once at startup because the SpriteManager
// belongs to the engine and outlives all the scenes.
struct GameSprites {
    ECSEngine::SpriteID star = 0;
    ECSEngine::SpriteID player = 0;
    ECSEngine::SpriteID playerStepA = 0;
    ECSEngine::SpriteID playerStepB = 0;
    std::array<ECSEngine::SpriteID, 10> digits{};

    std::vector<ECSEngine::SpriteID> enemyWalk;  // walk cycle frames
    ECSEngine::SpriteID heartFull = 0;
    ECSEngine::SpriteID heartEmpty = 0;
    ECSEngine::SpriteID hurtParticle = 0;
    ECSEngine::SpriteID stompParticle = 0;
    ECSEngine::SpriteID doorClosed = 0;
    ECSEngine::SpriteID doorOpen = 0;

    ECSEngine::SpriteID screenBackground = 0;
    ECSEngine::SpriteID bannerTitle = 0;
    ECSEngine::SpriteID bannerGameOver = 0;
    ECSEngine::SpriteID bannerWin = 0;
    ECSEngine::SpriteID bannerPause = 0;
};

// Everything the scene builders need. main.cpp owns it and it outlives engine.Run(),
// so the scene callbacks can hold a reference to it.
struct GameContext {
    Engine& engine;
    std::string resourcePath;
    GameSprites sprites;
    std::shared_ptr<ECSEngine::RunState> run;
};

// Registers the sounds and the shared sprites with the engine's managers.
GameSprites LoadSharedAssets(Engine& engine, const std::string& resourcePath);
