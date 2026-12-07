#include "Constants.h"
#include "GameContext.h"

namespace {

const char* kTileSheet = "spritesheet-tiles-default.png";
const char* kCharacterSheet = "spritesheet-characters-default.png";
const char* kBackgroundSheet = "spritesheet-backgrounds-default.png";
const char* kEnemySheet = "spritesheet-enemies-default.png";

const ECSEngine::Rect kStarSource(640, 320, 64, 64);
const ECSEngine::Rect kPlayerSource(0, 0, 128, 128);
const ECSEngine::Rect kPlayerStepA(0, 128, 128, 128);
const ECSEngine::Rect kPlayerStepB(0, 384, 128, 128);
const ECSEngine::Rect kEnemyWalkA(128, 128, 64, 64);   // purple slime
const ECSEngine::Rect kEnemyWalkB(128, 192, 64, 64);   // purple slime, squashed
const ECSEngine::Rect kHeartFullSource(832, 0, 64, 64);
const ECSEngine::Rect kHeartEmptySource(768, 1088, 64, 64);
const ECSEngine::Rect kHurtParticleSource(896, 64, 64, 64);   // pink gem
const ECSEngine::Rect kStompParticleSource(896, 128, 64, 64); // blue gem
const ECSEngine::Rect kDoorClosedSource(960, 128, 64, 128);  // blue door with a keyhole
const ECSEngine::Rect kDoorOpenSource(960, 0, 64, 128);      // open doorway
const ECSEngine::Rect kScreenBackgroundSource(0, 256, 256, 256);  // plain sky blue
const ECSEngine::Rect kBannerSource(0, 0, kBannerWidth, kBannerHeight);

// digits 0..9 are stacked in one column of the tile sheet, 0 at the bottom
ECSEngine::Rect DigitSource(int digit) {
    return ECSEngine::Rect(832.0f, 832.0f - 64.0f * static_cast<float>(digit), 64.0f, 64.0f);
}

}  // namespace

GameSprites LoadSharedAssets(Engine& engine, const std::string& path) {
    auto& sounds = engine.GetSoundManager();
    sounds.RegisterSound(path + "sfx_jump.ogg", ECSEngine::kSoundJump);
    sounds.RegisterSound(path + "footstep_grass_003.ogg", ECSEngine::kSoundLand);
    sounds.RegisterSound(path + "sfx_gem.ogg", ECSEngine::kSoundStar);
    sounds.RegisterSound(path + "footstep_snow_001.ogg", ECSEngine::kSoundWallSlide);
    sounds.RegisterSound(path + "error_008.ogg", ECSEngine::kSoundHurt);
    sounds.RegisterSound(path + "sfx_jump-high.ogg", ECSEngine::kSoundStomp);
    sounds.RegisterSound(path + "laserLarge_000.ogg", ECSEngine::kSoundDoor);

    auto& sprites = engine.GetSpriteManager();
    GameSprites s;
    s.star = sprites.RegisterTexture(path + kTileSheet, kStarSource);
    for (int d = 0; d < 10; ++d) {
        s.digits[static_cast<std::size_t>(d)] = sprites.RegisterTexture(path + kTileSheet, DigitSource(d));
    }
    s.heartFull = sprites.RegisterTexture(path + kTileSheet, kHeartFullSource);
    s.heartEmpty = sprites.RegisterTexture(path + kTileSheet, kHeartEmptySource);
    s.hurtParticle = sprites.RegisterTexture(path + kTileSheet, kHurtParticleSource);
    s.stompParticle = sprites.RegisterTexture(path + kTileSheet, kStompParticleSource);
    s.doorClosed = sprites.RegisterTexture(path + kTileSheet, kDoorClosedSource);
    s.doorOpen = sprites.RegisterTexture(path + kTileSheet, kDoorOpenSource);
    s.enemyWalk = {sprites.RegisterTexture(path + kEnemySheet, kEnemyWalkA),
                   sprites.RegisterTexture(path + kEnemySheet, kEnemyWalkB)};
    s.player = sprites.RegisterTexture(path + kCharacterSheet, kPlayerSource);
    s.playerStepA = sprites.RegisterTexture(path + kCharacterSheet, kPlayerStepA);
    s.playerStepB = sprites.RegisterTexture(path + kCharacterSheet, kPlayerStepB);

    s.screenBackground = sprites.RegisterTexture(path + kBackgroundSheet, kScreenBackgroundSource);
    s.bannerTitle = sprites.RegisterTexture(path + "ui_title.png", kBannerSource);
    s.bannerGameOver = sprites.RegisterTexture(path + "ui_game_over.png", kBannerSource);
    s.bannerWin = sprites.RegisterTexture(path + "ui_win.png", kBannerSource);
    s.bannerPause = sprites.RegisterTexture(path + "ui_paused.png", kBannerSource);
    return s;
}
