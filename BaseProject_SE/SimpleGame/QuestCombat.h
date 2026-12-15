#pragma once
#include "AutoTarget.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>
#include "MainQuest.h"
#include "CharacterVisual.h"
#include "Profiler.h"
#include "PlayerActions.h"
#include "MonsterSkills.h"
#include "MonsterAnimation.h"

namespace MainQuest
{
struct Point
{
    float x = 0, y = 0;
};

inline float Distance(Point a, Point b)
{
    return std::hypot(a.x - b.x, a.y - b.y);
}

inline Point Direction(Point a, Point b)
{
    const float length = (std::max)(.001f, Distance(a, b));
    return {(b.x - a.x) / length, (b.y - a.y) / length};
}

struct Enemy
{
    Point position;
    Point aim;
    float health = 24;
    float timer = 0;
    int phase = 0;
    int pattern = 0;
    bool boss = false;
    bool carouselBoss = false;
    float enhancedBossMaxHealth = 0;
    bool bossAttackEnraged = false;
    float attackMotion = 0;
    int kind = 1;
    Point facing{.70710678f, -.70710678f};

    bool EnhancedBoss() const
    {
        return enhancedBossMaxHealth > 0;
    }

    bool Enraged() const
    {
        return EnhancedBoss() && health <= enhancedBossMaxHealth * .5f;
    }

    float BossRadius() const
    {
        const float radius = pattern == 2 ? 2.f : 2.4f;
        return radius + (bossAttackEnraged ? .55f : EnhancedBoss() ? .3f : 0.f) +
               (carouselBoss ? .3f : 0.f);
    }

    float ChargeSpeed() const
    {
        return (bossAttackEnraged ? 12.f : EnhancedBoss() ? 10.f : 9.f) +
               (carouselBoss ? 1.5f : 0.f);
    }

    float BossRecovery() const
    {
        return carouselBoss ? (bossAttackEnraged ? .72f : 1.05f)
                            : bossAttackEnraged ? .7f : EnhancedBoss() ? .95f : 1.3f;
    }
};

inline Point BossFanDirection(Point facing, int ray)
{
    const float angle = ray * .22f;
    const float c = std::cos(angle), s = std::sin(angle);
    return {facing.x * c - facing.y * s, facing.x * s + facing.y * c};
}

struct Shot
{
    Point position, direction;
    float age = 0;
    float damage = 10;
    bool mirror = false;
    unsigned id = 0;
    float launchHeight = 0;
    Point wandFacing{};
};

struct DamageNumber
{
    Point position;
    int amount = 0;
    float age = 0;
    unsigned id = 0;
};

class Combat
{
  public:
    std::vector<Enemy> enemies;
    std::vector<Shot> shots;
    std::vector<DamageNumber> damageNumbers;
    float health = 60, mana = 30;
    float hurt = 0, cast = 0, attackCooldown = 0;
    float burst = 0, burstCooldown = 0;
    Point burstOrigin;
    float starfall = 0, starfallCooldown = 0;
    Point starfallOrigin;
    unsigned nextShot = 1;
    unsigned nextDamageNumber = 1;
    bool castMirror = false;
    Point castDirection{.70710678f, -.70710678f};
    bool variedSkills = false;
    bool distinctCloseRangeSkills = false;
    bool advanceQuestOnDefeat = true;
    std::vector<MonsterSkills::Projectile> hostileShots;
    std::vector<MonsterSkills::Poison> poisonZones;
    PlayerActions actions;

    bool Dead() const
    {
        return health <= 0;
    }

    void Enter(State& quest)
    {
        enemies.clear();
        hostileShots.clear();
        poisonZones.clear();
        actions = PlayerActions{};
        shots.clear();
        damageNumbers.clear();
        nextDamageNumber = 1;
        hurt = cast = attackCooldown = burst = burstCooldown = 0;
        starfall = starfallCooldown = 0;
        health = float(quest.progress.stats.maxHealth);
        mana = float(quest.progress.stats.maxMana);
        if (quest.step == Step::Escape || quest.step == Step::Shadows)
        {
            quest.defeated = 0;
            const float start = quest.step == Step::Escape ? 18.f : 9.f;
            for (int i = 0; i < 3; ++i)
            {
                Enemy enemy;
                enemy.position = {start + i * 1.5f, 7.f + i};
                enemies.push_back(enemy);
            }
        }
        else if (quest.step == Step::Boss)
        {
            Enemy boss;
            boss.position = {15, 8};
            boss.health = 160;
            boss.boss = true;
            enemies.push_back(boss);
        }
    }

    void HitPlayer(float damage)
    {
        if (hurt <= 0 && !Dead())
        {
            health = (std::max)(0.f, health - damage);
            hurt = .7f;
        }
    }

    void Damage(Enemy& enemy, float damage, State& quest)
    {
        if (enemy.health <= 0)
        {
            return;
        }
        if (enemy.carouselBoss)
        {
            // The carousel guards during its attacks and opens after each pattern.
            damage *= enemy.phase == 3 ? 1.35f : .5f;
        }
        if (damageNumbers.size() < 64)
        {
            damageNumbers.push_back(
                {enemy.position, (std::max)(1, int(std::round(damage))), 0, nextDamageNumber++});
            Performance::Profiler::Get().Count("combat.damage_popups_spawned_count");
        }
        enemy.health -= damage;
        if (enemy.health <= 0)
        {
            if (advanceQuestOnDefeat)
            {
                quest.Emit(Event::Defeat);
            }
            Performance::Profiler::Get().Count("quest.enemy_deaths");
        }
    }

    bool Attack(Point player, Point facing, State& quest, float height = 0,
                const std::function<bool(Point)>& walkable = {})
    {
        if (!quest.CanFight() || Dead() || attackCooldown > 0 ||
            (quest.step != Step::Shadows && quest.step != Step::Boss))
        {
            return false;
        }
        if (!actions.Fire(mana))
        {
            return false;
        }
        castDirection = facing;
        AutoTarget::Selection aim(player.x, player.y, facing.x, facing.y, 10.f,
                                  AutoTarget::Mode::Nearest);
        {
            Performance::Scope scope("cpu.combat.auto_target_ms");
            for (const auto& enemy : enemies)
            {
                if (enemy.health > 0 && Distance(player, enemy.position) < aim.distance)
                {
                    aim.Consider(enemy.position.x, enemy.position.y, true,
                                 !walkable || ClearPath(player, enemy.position, walkable));
                }
            }
        }
        cast = CharacterVisual::CastDuration;
        castMirror = castDirection.x - castDirection.y < 0;
        attackCooldown = .5f;
        shots.push_back({player, {aim.directionX, aim.directionY}, 0,
                         float(quest.progress.stats.attack), castMirror, nextShot++, height,
                         castDirection});
        Performance::Profiler::Get().Count("combat.basic_attacks_count");
        return true;
    }

    bool UsePotion(State& quest)
    {
        if (!quest.active || Dead() || quest.progress.potions <= 0 ||
            health >= quest.progress.stats.maxHealth)
        {
            return false;
        }
        --quest.progress.potions;
        health = (std::min)(float(quest.progress.stats.maxHealth),
                            health + quest.progress.stats.maxHealth * .45f);
        actions.MarkRecovery(false);
        Performance::Profiler::Get().Count("quest.potions_used");
        return true;
    }

    void Burst(Point player, State& quest)
    {
        if (!quest.CanFight() || Dead() || actions.reload > 0 || mana < 10 || burstCooldown > 0 ||
            (quest.step != Step::Shadows && quest.step != Step::Boss))
        {
            return;
        }
        mana -= 10;
        burst = .65f;
        burstCooldown = 2;
        burstOrigin = player;
        for (auto& enemy : enemies)
        {
            if (Distance(enemy.position, player) <= 3)
            {
                Damage(enemy, float(quest.progress.stats.attack * 3), quest);
            }
        }
        Performance::Profiler::Get().Count("combat.star_burst_count");
    }

    using Collision = std::function<bool(Point)>;

    static bool ClearPath(Point from, Point to, const Collision& walkable)
    {
        const int steps = (std::max)(1, int(std::ceil(Distance(from, to) / .2f)));
        for (int i = 1; i <= steps; ++i)
        {
            const float t = float(i) / steps;
            if (!walkable({from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t}))
            {
                return false;
            }
        }
        return true;
    }

    void Starfall(Point player, Point facing, State& quest, const Collision& walkable)
    {
        if (!quest.CanFight() || Dead() || actions.reload > 0 || mana < 8 || starfallCooldown > 0 ||
            (quest.step != Step::Shadows && quest.step != Step::Boss))
        {
            return;
        }
        Point target = player;
        for (int tile = 1; tile <= 4; ++tile)
        {
            const Point next{player.x + facing.x * tile, player.y + facing.y * tile};
            if (!ClearPath(target, next, walkable))
            {
                break;
            }
            target = next;
        }
        if (Distance(player, target) < .5f)
        {
            return;
        }
        mana -= 8;
        starfall = .65f;
        starfallCooldown = 3.f;
        starfallOrigin = target;
        for (auto& enemy : enemies)
        {
            if (enemy.health > 0 && Distance(enemy.position, target) <= 1.8f &&
                ClearPath(target, enemy.position, walkable))
            {
                Damage(enemy, float(quest.progress.stats.attack * 2), quest);
            }
        }
        Performance::Profiler::Get().Count("combat.starfall_count");
    }

    void EnemySpell(const Enemy& enemy, int level, int defense)
    {
        const auto skill = MonsterSkills::Get(enemy.kind);
        const int damage = (std::max)(1, 4 + level * 2 - defense);
        if (skill.style == MonsterSkills::Style::Poison)
        {
            if (poisonZones.size() < 12)
            {
                poisonZones.push_back({{enemy.aim.x, enemy.aim.y}, damage, nextShot++});
            }
        }
        else if (hostileShots.size() < 46)
        {
            const int count = skill.style == MonsterSkills::Style::Fan ? 3 : 1;
            for (int i = 0; i < count; ++i)
            {
                const float angle = count == 1 ? 0.f : (i - 1) * .24f;
                const float c = std::cos(angle), s = std::sin(angle);
                hostileShots.push_back({{enemy.position.x, enemy.position.y},
                                        {enemy.facing.x * c - enemy.facing.y * s,
                                         enemy.facing.x * s + enemy.facing.y * c},
                                        damage,
                                        nextShot++});
            }
        }
        Performance::Profiler::Get().Count("quest.enemy_skills_cast_count");
    }

    static void Move(Point& p, Point direction, float distance, const Collision& walkable)
    {
        const int steps = (std::max)(1, int(std::ceil(distance / .12f)));
        for (int i = 0; i < steps; ++i)
        {
            Point next = {p.x + direction.x * distance / steps,
                          p.y + direction.y * distance / steps};
            if (walkable({next.x, p.y}))
            {
                p.x = next.x;
            }
            if (walkable({p.x, next.y}))
            {
                p.y = next.y;
            }
        }
    }

    void Update(float dt, Point& player, State& quest, const Collision& walkable)
    {
        Performance::Scope scope("cpu.quest.combat_update_ms");
        for (auto& number : damageNumbers)
        {
            number.age += dt;
        }
        damageNumbers.erase(
            std::remove_if(damageNumbers.begin(), damageNumbers.end(),
                           [](const DamageNumber& number)
                           {
                               return number.age >= .85f;
                           }),
            damageNumbers.end());
        if (Dead())
        {
            return;
        }
        hurt -= dt;
        actions.Update(dt, mana, float(quest.progress.stats.maxMana));
        cast -= dt;
        attackCooldown -= dt;
        burstCooldown -= dt;
        burst -= dt;
        starfall -= dt;
        starfallCooldown -= dt;
        static constexpr float shotDuration = 10.f / CharacterVisual::SpellSpeed;
        for (auto& shot : shots)
        {
            const int substeps =
                (std::max)(1, int(std::ceil(CharacterVisual::SpellSpeed * dt / .12f)));
            for (int i = 0; i < substeps && shot.age < shotDuration; ++i)
            {
                shot.position.x += shot.direction.x * CharacterVisual::SpellSpeed * dt / substeps;
                shot.position.y += shot.direction.y * CharacterVisual::SpellSpeed * dt / substeps;
                shot.age += dt / substeps;
                if (!walkable(shot.position))
                {
                    shot.age = shotDuration;
                    break;
                }
                for (auto& enemy : enemies)
                {
                    if (enemy.health > 0 &&
                        Distance(shot.position, enemy.position) < (enemy.boss ? 1.35f : .95f))
                    {
                        Damage(enemy, shot.damage, quest);
                        shot.age = shotDuration;
                        break;
                    }
                }
            }
        }
        shots.erase(std::remove_if(shots.begin(), shots.end(),
                                   [](const Shot& shot)
                                   {
                                       return shot.age >= shotDuration;
                                   }),
                    shots.end());
        for (auto& enemy : enemies)
        {
            if (enemy.health <= 0 || Dead())
            {
                continue;
            }
            enemy.timer -= dt;
            const float distance = Distance(player, enemy.position);
            if (!enemy.boss)
            {
                if (variedSkills)
                {
                    const auto skill = MonsterSkills::Get(enemy.kind);
                    const bool sight = ClearPath(enemy.position, player, walkable);
                    if (distinctCloseRangeSkills && enemy.phase == 2)
                    {
                        Move(enemy.position, enemy.facing, 8.f * dt, walkable);
                        if (Distance(enemy.position, player) < .95f)
                        {
                            HitPlayer(8.f);
                            enemy.phase = 0;
                        }
                        else if (enemy.attackMotion <= .14f)
                        {
                            enemy.phase = 0;
                        }
                        MonsterAnimation::Advance(enemy.attackMotion, dt);
                        continue;
                    }
                    if (MonsterAnimation::Advance(enemy.attackMotion, dt))
                    {
                        if (distinctCloseRangeSkills && skill.style == MonsterSkills::Style::Charge)
                        {
                            enemy.phase = 2;
                        }
                        else if (distinctCloseRangeSkills && skill.style == MonsterSkills::Style::Melee)
                        {
                            if (distance < 1.15f)
                            {
                                HitPlayer(6.f);
                            }
                        }
                        else
                        {
                            EnemySpell(enemy, quest.progress.stats.level, quest.progress.stats.defense);
                        }
                    }
                    if (enemy.attackMotion <= 0)
                    {
                        if (distance > skill.range * .8f || !sight)
                        {
                            const Point before = enemy.position;
                            Move(enemy.position, Direction(enemy.position, player), 1.7f * dt,
                                 walkable);
                            if (Distance(before, enemy.position) > .001f)
                            {
                                enemy.facing = Direction(before, enemy.position);
                            }
                        }
                        if (distance < skill.range && enemy.timer <= 0 && sight)
                        {
                            enemy.aim = player;
                            enemy.facing = Direction(enemy.position, player);
                            enemy.attackMotion = MonsterAnimation::Duration;
                            enemy.timer = skill.cooldown;
                        }
                    }
                    continue;
                }
                if (MonsterAnimation::Advance(enemy.attackMotion, dt) && distance < 1.1f)
                {
                    HitPlayer(6);
                }
                if (enemy.attackMotion <= 0)
                {
                    const Point before = enemy.position;
                    Move(enemy.position, Direction(enemy.position, player), 2.1f * dt, walkable);
                    if (Distance(before, enemy.position) > .001f)
                    {
                        enemy.facing = Direction(before, enemy.position);
                    }
                    if (distance < .9f && enemy.timer <= 0)
                    {
                        enemy.facing = Direction(enemy.position, player);
                        enemy.attackMotion = MonsterAnimation::Duration;
                        enemy.timer = 1.4f;
                    }
                }
                continue;
            }
            if (enemy.phase == 0)
            {
                const float attackRange = enemy.EnhancedBoss() && enemy.pattern >= 2 ? 7.f : 4.f;
                if (distance > attackRange)
                {
                    enemy.facing = Direction(enemy.position, player);
                    const float speed = enemy.Enraged() ? 2.65f : enemy.EnhancedBoss() ? 2.2f : 1.7f;
                    Move(enemy.position, enemy.facing, speed * dt, walkable);
                }
                else if (enemy.timer <= 0)
                {
                    enemy.aim = player;
                    enemy.facing = Direction(enemy.position, player);
                    enemy.phase = 1;
                    enemy.bossAttackEnraged = enemy.Enraged();
                    enemy.timer = enemy.carouselBoss ? (enemy.Enraged() ? .58f : .75f)
                                  : enemy.Enraged() ? .65f
                                  : enemy.EnhancedBoss() ? .85f : 1.1f;
                }
            }
            else if (enemy.phase == 1 && enemy.timer <= 0)
            {
                if (enemy.pattern == 1)
                {
                    enemy.phase = 2;
                    enemy.timer = .5f;
                }
                else
                {
                    if (enemy.pattern == 3)
                    {
                        const int spread = enemy.bossAttackEnraged ? 3 : 2;
                        for (int ray = -spread; ray <= spread; ++ray)
                        {
                            const Point direction = BossFanDirection(enemy.facing, ray);
                            hostileShots.push_back({{enemy.position.x, enemy.position.y},
                                                    {direction.x, direction.y},
                                                    enemy.carouselBoss ? 19 : 14,
                                                    nextShot++, 2.f});
                        }
                    }
                    else
                    {
                        if (enemy.pattern == 2 && walkable(enemy.aim))
                        {
                            enemy.position = enemy.aim;
                        }
                        if (Distance(player, enemy.pattern == 2 ? enemy.aim : enemy.position) <
                            enemy.BossRadius())
                        {
                            HitPlayer(enemy.carouselBoss ? (enemy.bossAttackEnraged ? 27.f : 22.f)
                                      : enemy.bossAttackEnraged ? 23.f
                                      : enemy.EnhancedBoss()      ? 19.f
                                                             : 15.f);
                        }
                    }
                    enemy.phase = 3;
                    enemy.timer = enemy.BossRecovery();
                }
            }
            else if (enemy.phase == 2)
            {
                // Keep the windup direction after passing the target; never reverse mid-charge.
                Move(enemy.position, enemy.facing, enemy.ChargeSpeed() * dt, walkable);
                if (Distance(player, enemy.position) < 1.2f)
                {
                    HitPlayer(enemy.carouselBoss ? (enemy.bossAttackEnraged ? 23.f : 19.f)
                              : enemy.bossAttackEnraged ? 19.f
                              : enemy.EnhancedBoss() ? 16.f : 12.f);
                }
                if (enemy.timer <= 0)
                {
                    enemy.phase = 3;
                    enemy.timer = enemy.BossRecovery();
                }
            }
            else if (enemy.phase == 3 && enemy.timer <= 0)
            {
                enemy.pattern = (enemy.pattern + 1) % (enemy.EnhancedBoss() ? 4 : 3);
                enemy.phase = 0;
            }
        }
        if (variedSkills)
        {
            Performance::Scope skillScope("cpu.quest.enemy_skills_update_ms");
            hostileShots.erase(std::remove_if(hostileShots.begin(), hostileShots.end(),
                                              [&](MonsterSkills::Projectile& shot)
                                              {
                                                  return !MonsterSkills::Advance(
                                                      shot, dt,
                                                      [&](Hunting::Position p)
                                                      {
                                                          return !walkable({p.x, p.y});
                                                      },
                                                      [&](Hunting::Position p)
                                                      {
                                                          if (Distance({p.x, p.y}, player) < .4f)
                                                          {
                                                              HitPlayer(float(shot.damage));
                                                              return true;
                                                          }
                                                          return false;
                                                      });
                                              }),
                               hostileShots.end());
            for (auto& poison : poisonZones)
            {
                if (poison.Advance(dt) &&
                    Distance({poison.position.x, poison.position.y}, player) <
                        MonsterSkills::Poison::Radius &&
                    ClearPath({poison.position.x, poison.position.y}, player, walkable))
                {
                    HitPlayer(float(poison.damage));
                }
            }
            poisonZones.erase(std::remove_if(poisonZones.begin(), poisonZones.end(),
                                             [](const MonsterSkills::Poison& poison)
                                             {
                                                 return poison.age >=
                                                        MonsterSkills::Poison::Duration;
                                             }),
                              poisonZones.end());
            Performance::Profiler::Get().Gauge("quest.enemy_projectiles_count",
                                               double(hostileShots.size()));
            Performance::Profiler::Get().Gauge("quest.enemy_poison_zones_count",
                                               double(poisonZones.size()));
        }
        Performance::Profiler::Get().Gauge("quest.projectiles_alive", double(shots.size()));
    }
};
} // namespace MainQuest
