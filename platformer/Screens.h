#pragma once

#include <memory>

#include "GameContext.h"

// The screens around the levels. Each one is a background, a banner image and a MenuSystem.
//   title     Enter starts a new run at level 1, Escape quits
//   game over Enter goes back to the title
//   win       Enter goes back to the title
//   pause     goes on top of a level: Escape, P or Enter goes back to the level,
//             Q goes back to the title
std::shared_ptr<Scene> BuildTitle(GameContext& game);
std::shared_ptr<Scene> BuildGameOver(GameContext& game);
std::shared_ptr<Scene> BuildWin(GameContext& game);
std::shared_ptr<Scene> BuildPause(GameContext& game);
