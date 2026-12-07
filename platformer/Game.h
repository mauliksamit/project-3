#pragma once

#include "ECSEngine.h"

// The full component list for the platformer. Every .cpp in platformer/ includes this,
// so they all see the same Engine type. New components also go in engine/ECSEngine.h.
#define COMPONENTS                                                                             \
    ECSEngine::LocationComponent, ECSEngine::MovementComponent, ECSEngine::CollisionComponent, \
        ECSEngine::SpriteComponent, ECSEngine::SpawnComponent, ECSEngine::CameraComponent,     \
        ECSEngine::CameraFollowerComponent, ECSEngine::InputComponent,                         \
        ECSEngine::GravityComponent, ECSEngine::CameraShakeComponent,                          \
        ECSEngine::ScoreComponent, ECSEngine::RespawnComponent,                                \
        ECSEngine::ParallaxComponent, ECSEngine::ParticleComponent, ECSEngine::LightComponent, \
        ECSEngine::FlockComponent, ECSEngine::EnemyComponent, ECSEngine::LivesComponent,       \
        ECSEngine::DoorComponent

using Engine = ECSEngine::ECSEngine<COMPONENTS>;
using Scene = ECSEngine::SceneView<COMPONENTS>;
