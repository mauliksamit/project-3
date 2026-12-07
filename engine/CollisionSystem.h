#pragma once

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "CameraComponent.h"
#include "CameraShakeComponent.h"
#include "CollisionComponent.h"
#include "Constants.h"
#include "GameObjects.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "MovementComponent.h"
#include "RespawnComponent.h"
#include "RunState.h"
#include "ScoreComponent.h"
#include "Scene.h"
#include "SystemManager.h"

namespace ECSEngine {

// Particle sprites for CollisionSystem's bursts.
struct CollisionEffects {
    SpriteID starSparkle = 0;  // star picked up
    SpriteID hurt = 0;         // player lost a life
    SpriteID stomp = 0;        // enemy stomped
};

// Detects and resolves collisions after MovementSystem has moved everything.
//
// Dynamic vs static: the move from previousCollisionBox to the current box is replayed one
// axis at a time (x first, then y), so an entity sliding down a wall never snags on the seam
// between two wall tiles. Afterwards the contact flags are set by probing 1px around the box.
// Dynamic vs dynamic: the player collects collectables, stomps enemies or gets hurt by them,
// stars bounce off each other.
//
// Damage (spikes or an enemy's side) costs one RunState life and sends the player to its
// RespawnComponent. At 0 lives it sets RunState::outOfLives instead and LevelFlowSystem
// shows the game over screen.
//
// Side effects: plays sounds, adds to ScoreComponent::score, starts a CameraShakeComponent
// shake, removes collected/stomped entities and spawns particle bursts. Removing and
// spawning both wait until after all the loops, since either one can invalidate the
// component references the loops hold.
template <typename... Components>
class CollisionSystem : public System<Components...> {
public:
    CollisionSystem(std::shared_ptr<RunState> run, CollisionEffects effects)
        : mRun(std::move(run)), mEffects(effects) {}

    const std::string& GetName() const override {
        static std::string name("CollisionSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        auto& colliders = em.template GetComponentStorage<CollisionComponent>();

        mStatics.clear();
        mDynamics.clear();
        mToRemove.clear();
        mBursts.clear();

        // 1. split colliders and clear last frame's contact flags
        for (std::size_t i = 0; i < colliders.mStorage.size(); ++i) {
            if (!colliders.mValid[i] ||
                !em.template HasComponent<LocationComponent>(colliders.mOwner[i])) {
                continue;
            }
            CollisionComponent& c = colliders.mStorage[i];
            if (c.staticEntity) {
                mStatics.push_back({i, WorldBox(scene, colliders.mOwner[i], c)});
                continue;
            }

            mDynamics.push_back({i, static_cast<bool>(c.onGround),
                                 static_cast<bool>(c.onLeftWall || c.onRightWall)});
            c.onGround = c.onCeiling = c.onLeftWall = c.onRightWall = 0;
        }

        // 2. dynamic vs static
        for (const DynamicInfo& info : mDynamics) {
            ResolveAgainstStatics(engine, scene, info);
        }

        // 3. dynamic vs dynamic
        for (std::size_t a = 0; a < mDynamics.size(); ++a) {
            for (std::size_t b = a + 1; b < mDynamics.size(); ++b) {
                ResolvePair(engine, scene, mDynamics[a].slot, mDynamics[b].slot);
            }
        }

        // 4. remove collected entities now that no references are held
        std::sort(mToRemove.begin(), mToRemove.end());
        mToRemove.erase(std::unique(mToRemove.begin(), mToRemove.end()), mToRemove.end());
        for (EntityID id : mToRemove) {
            em.RemoveEntity(id);
        }

        // 5. particles, now that nothing holds a component reference
        for (const Burst& burst : mBursts) {
            SpawnParticles(scene, burst.center, burst.count, burst.sprite, burst.speed,
                           burst.lifetime);
        }
        return kContinue;
    }

private:
    struct DynamicInfo {
        std::size_t slot;  // index into the CollisionComponent storage
        bool wasOnGround;
        bool wasOnWall;
    };

    // statics never move, so their world box only gets worked out once per frame
    struct StaticInfo {
        std::size_t slot;  // index into the CollisionComponent storage
        Rect box;          // world space
    };

    // a particle burst queued during the loops, spawned at the end of Run
    struct Burst {
        Point2D center;
        SpriteID sprite;
        int count;
        float speed;
        int lifetime;
    };

    static constexpr float kShakeMinSpeed = 4.0f;   // slower hits don't shake the camera
    static constexpr float kShakeScale = 0.25f;     // shake px per px/frame of impact
    static constexpr float kShakeMax = 4.0f;
    static constexpr int kShakeFrames = 6;
    static constexpr float kLandSoundMinSpeed = 2.0f;
    static constexpr float kStopSpeed = 0.5f;       // bounces slower than this just stop
    static constexpr float kStompBounce = 12.0f;    // upward speed after stomping an enemy
    static constexpr float kStompSlack = 16.0f;     // px the player's feet can be below the
                                                    // enemy's top last frame and still stomp

    Rect WorldBox(SceneView<Components...>* scene, EntityID id, const CollisionComponent& c) {
        return c.collisionBox.Translated(
            scene->GetEntityManager().template GetComponent<LocationComponent>(id).loc);
    }

    void ResolveAgainstStatics(EngineView<Components...>* engine, SceneView<Components...>* scene,
                               const DynamicInfo& info) {
        auto& em = scene->GetEntityManager();
        auto& colliders = em.template GetComponentStorage<CollisionComponent>();
        CollisionComponent& dyn = colliders.mStorage[info.slot];
        EntityID id = colliders.mOwner[info.slot];
        LocationComponent& location = em.template GetComponent<LocationComponent>(id);
        const bool isPlayer = em.template HasComponent<InputComponent>(id);

        Point2D velocity;
        if (em.template HasComponent<MovementComponent>(id)) {
            velocity = em.template GetComponent<MovementComponent>(id).velocity;
        }
        const Point2D impactVelocity = velocity;

        const Rect current = dyn.collisionBox.Translated(location.loc);
        Rect box = dyn.previousCollisionBox;
        const Point2D delta = current.topLeft - box.topLeft;
        bool hitX = false, hitY = false, damaged = false;

        // x axis
        box.topLeft.x += delta.x;
        for (const StaticInfo& tile : mStatics) {
            const CollisionComponent& stat = colliders.mStorage[tile.slot];
            const Rect& other = tile.box;
            if (!Intersects(box, other)) {
                continue;
            }
            damaged = damaged || stat.doesDamage;
            if (delta.x > 0) {
                box.topLeft.x = other.Left() - box.width;
            } else if (delta.x < 0) {
                box.topLeft.x = other.Right();
            } else {
                continue;  // started inside it, let the y pass or next frame sort it out
            }
            hitX = true;
        }

        // y axis
        box.topLeft.y += delta.y;
        for (const StaticInfo& tile : mStatics) {
            const CollisionComponent& stat = colliders.mStorage[tile.slot];
            const Rect& other = tile.box;
            if (!Intersects(box, other)) {
                continue;
            }
            damaged = damaged || stat.doesDamage;
            if (delta.y > 0) {
                box.topLeft.y = other.Top() - box.height;
            } else if (delta.y < 0) {
                box.topLeft.y = other.Bottom();
            } else {
                continue;
            }
            hitY = true;
        }

        // spikes: lose a life and go back to the respawn point
        if (damaged && isPlayer) {
            HurtPlayer(engine, scene, id);
            return;
        }

        if (hitX) {
            velocity.x = std::fabs(velocity.x) < kStopSpeed ? 0 : -velocity.x * dyn.restitution;
        }
        if (hitY) {
            velocity.y = std::fabs(velocity.y) < kStopSpeed ? 0 : -velocity.y * dyn.restitution;
        }
        location.loc = box.topLeft - dyn.collisionBox.topLeft;

        if (em.template HasComponent<MovementComponent>(id)) {
            em.template GetComponent<MovementComponent>(id).velocity = velocity;
        }

        SetContactFlags(dyn, box);

        if (!isPlayer) {
            return;
        }
        if (dyn.onGround && !info.wasOnGround && impactVelocity.y >= kLandSoundMinSpeed) {
            engine->GetSoundManager().GetSound(kSoundLand).play();
        }
        // shake only on a new contact, not every frame while pressed into a wall
        if (hitY && !info.wasOnGround && std::fabs(impactVelocity.y) >= kShakeMinSpeed) {
            StartShake(scene, Point2D(0.0f, Sign(impactVelocity.y)), std::fabs(impactVelocity.y));
        } else if (hitX && !info.wasOnWall && std::fabs(impactVelocity.x) >= kShakeMinSpeed) {
            StartShake(scene, Point2D(Sign(impactVelocity.x), 0.0f), std::fabs(impactVelocity.x));
        }
    }

    // Probes 1px around the resolved box so the flags stay set while resting or sliding,
    // even on frames where the entity didn't move into the surface.
    void SetContactFlags(CollisionComponent& dyn, const Rect& box) {
        const Rect below = box.Translated(Point2D(0.0f, 1.0f));
        const Rect above = box.Translated(Point2D(0.0f, -1.0f));
        const Rect left = box.Translated(Point2D(-1.0f, 0.0f));
        const Rect right = box.Translated(Point2D(1.0f, 0.0f));
        for (const StaticInfo& tile : mStatics) {
            const Rect& other = tile.box;
            if (Intersects(below, other)) dyn.onGround = 1;
            if (Intersects(above, other)) dyn.onCeiling = 1;
            if (Intersects(left, other)) dyn.onLeftWall = 1;
            if (Intersects(right, other)) dyn.onRightWall = 1;
        }
    }

    void ResolvePair(EngineView<Components...>* engine, SceneView<Components...>* scene,
                     std::size_t slotA, std::size_t slotB) {
        auto& em = scene->GetEntityManager();
        auto& colliders = em.template GetComponentStorage<CollisionComponent>();
        EntityID a = colliders.mOwner[slotA];
        EntityID b = colliders.mOwner[slotB];
        if (IsQueuedForRemoval(a) || IsQueuedForRemoval(b)) {
            return;
        }
        CollisionComponent& ca = colliders.mStorage[slotA];
        CollisionComponent& cb = colliders.mStorage[slotB];
        Rect boxA = WorldBox(scene, a, ca);
        Rect boxB = WorldBox(scene, b, cb);
        if (!Intersects(boxA, boxB)) {
            return;
        }

        const bool aIsPlayer = em.template HasComponent<InputComponent>(a);
        const bool bIsPlayer = em.template HasComponent<InputComponent>(b);
        if (aIsPlayer && cb.collectable) {
            Collect(engine, scene, b);
            return;
        }
        if (bIsPlayer && ca.collectable) {
            Collect(engine, scene, a);
            return;
        }
        if ((aIsPlayer && cb.isEnemy) || (bIsPlayer && ca.isEnemy)) {
            const EntityID player = aIsPlayer ? a : b;
            const EntityID enemy = aIsPlayer ? b : a;
            const Rect& playerBefore = (aIsPlayer ? ca : cb).previousCollisionBox;
            const Rect& enemyBox = aIsPlayer ? boxB : boxA;
            PlayerTouchesEnemy(engine, scene, player, enemy, playerBefore, enemyBox);
            return;
        }
        if (aIsPlayer || bIsPlayer) {
            return;  // player walks through other dynamic things
        }
        if (ca.isEnemy || cb.isEnemy) {
            return;  // stars and other enemies pass through enemies
        }
        if (!em.template HasComponent<MovementComponent>(a) ||
            !em.template HasComponent<MovementComponent>(b)) {
            return;
        }

        // two stars: push apart on the shallower axis and swap that velocity component.
        // A star already touching a tile on the side it would be pushed towards stays put and
        // the other one moves the whole way, so a star resting on the floor isn't pushed into it.
        Point2D overlap = Overlap(boxA, boxB);
        Point2D& velA = em.template GetComponent<MovementComponent>(a).velocity;
        Point2D& velB = em.template GetComponent<MovementComponent>(b).velocity;
        Point2D& locA = em.template GetComponent<LocationComponent>(a).loc;
        Point2D& locB = em.template GetComponent<LocationComponent>(b).loc;
        if (overlap.x < overlap.y) {
            const float dirA = boxA.Center().x < boxB.Center().x ? -1.0f : 1.0f;  // A moves this way
            const bool aBlocked = dirA < 0 ? ca.onLeftWall : ca.onRightWall;
            const bool bBlocked = dirA < 0 ? cb.onRightWall : cb.onLeftWall;
            Point2D split = SplitPush(overlap.x, aBlocked, bBlocked);
            locA.x += dirA * split.x;
            locB.x -= dirA * split.y;
            std::swap(velA.x, velB.x);
        } else {
            const float dirA = boxA.Center().y < boxB.Center().y ? -1.0f : 1.0f;
            const bool aBlocked = dirA < 0 ? ca.onCeiling : ca.onGround;
            const bool bBlocked = dirA < 0 ? cb.onGround : cb.onCeiling;
            Point2D split = SplitPush(overlap.y, aBlocked, bBlocked);
            locA.y += dirA * split.x;
            locB.y -= dirA * split.y;
            std::swap(velA.y, velB.y);
        }
    }

    // How far A (x) and B (y) move to separate by `overlap`, given which side is blocked by a tile.
    static Point2D SplitPush(float overlap, bool aBlocked, bool bBlocked) {
        if (aBlocked && !bBlocked) return Point2D(0.0f, overlap);
        if (bBlocked && !aBlocked) return Point2D(overlap, 0.0f);
        return Point2D(overlap / 2, overlap / 2);
    }

    void Collect(EngineView<Components...>* engine, SceneView<Components...>* scene,
                 EntityID item) {
        mToRemove.push_back(item);
        mBursts.push_back({CenterOf(scene, item), mEffects.starSparkle, 10, 3.0f, 25});
        engine->GetSoundManager().GetSound(kSoundStar).play();
        auto& scores = scene->GetEntityManager().template GetComponentStorage<ScoreComponent>();
        for (std::size_t i = 0; i < scores.mStorage.size(); ++i) {
            if (scores.mValid[i]) {
                scores.mStorage[i].score += 1;
                break;
            }
        }
    }

    // Landing on top of the enemy while falling kills it and bounces the player up.
    // Touching it any other way hurts the player.
    void PlayerTouchesEnemy(EngineView<Components...>* engine, SceneView<Components...>* scene,
                            EntityID player, EntityID enemy, const Rect& playerBefore,
                            const Rect& enemyBox) {
        auto& em = scene->GetEntityManager();
        Point2D& velocity = em.template GetComponent<MovementComponent>(player).velocity;
        const bool wasAbove = playerBefore.Bottom() <= enemyBox.Top() + kStompSlack;
        if (wasAbove && velocity.y > 0) {
            mToRemove.push_back(enemy);
            mBursts.push_back({enemyBox.Center(), mEffects.stomp, 12, 4.0f, 30});
            velocity.y = -kStompBounce;
            engine->GetSoundManager().GetSound(kSoundStomp).play();
            return;
        }
        HurtPlayer(engine, scene, player);
    }

    // One life gone. With lives left the player goes back to its respawn point, otherwise
    // outOfLives is set and the scene ends at the end of this frame.
    // Only touches the Location/Movement values that already exist, so references stay valid.
    void HurtPlayer(EngineView<Components...>* engine, SceneView<Components...>* scene,
                    EntityID player) {
        if (mRun->outOfLives) {
            return;  // already out this frame, don't go below 0
        }
        auto& em = scene->GetEntityManager();
        mBursts.push_back({CenterOf(scene, player), mEffects.hurt, 16, 5.0f, 35});
        engine->GetSoundManager().GetSound(kSoundHurt).play();

        mRun->lives -= 1;
        if (mRun->lives <= 0) {
            mRun->lives = 0;
            mRun->outOfLives = true;
            return;
        }
        if (em.template HasComponent<RespawnComponent>(player)) {
            em.template GetComponent<LocationComponent>(player).loc =
                em.template GetComponent<RespawnComponent>(player).loc;
        }
        if (em.template HasComponent<MovementComponent>(player)) {
            em.template GetComponent<MovementComponent>(player).velocity = Point2D(0.0f, 0.0f);
        }
    }

    // centre of the entity's collision box in world space
    Point2D CenterOf(SceneView<Components...>* scene, EntityID id) {
        auto& em = scene->GetEntityManager();
        return WorldBox(scene, id, em.template GetComponent<CollisionComponent>(id)).Center();
    }

    // Adds (or resets) a CameraShakeComponent on every camera, so main.cpp doesn't have to add
    // one up front. Only touches the camera/shake storages, so collider references stay valid.
    void StartShake(SceneView<Components...>* scene, const Point2D& direction, float speed) {
        auto& em = scene->GetEntityManager();
        auto& cameras = em.template GetComponentStorage<CameraComponent>();
        const float magnitude = std::min(speed * kShakeScale, kShakeMax);
        for (std::size_t i = 0; i < cameras.mStorage.size(); ++i) {
            if (cameras.mValid[i]) {
                em.AddComponent(cameras.mOwner[i],
                                CameraShakeComponent{kShakeFrames, direction * magnitude});
            }
        }
    }

    bool IsQueuedForRemoval(EntityID id) const {
        return std::find(mToRemove.begin(), mToRemove.end(), id) != mToRemove.end();
    }

    std::vector<StaticInfo> mStatics;
    std::vector<DynamicInfo> mDynamics;
    std::vector<EntityID> mToRemove;
    std::vector<Burst> mBursts;
    std::shared_ptr<RunState> mRun;
    CollisionEffects mEffects;
};

}  // namespace ECSEngine
