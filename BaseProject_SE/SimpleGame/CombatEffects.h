#pragma once

#include "PlayerActions.h"
#include "CombatKeys.h"
#include "Profiler.h"
#include "Renderer.h"
#include "SceneGraph.h"
#include <cmath>
#include <string>

namespace CombatEffects
{
struct Color
{
    float r, g, b;
};

template <typename Point>
void Spark(Renderer& renderer, Point p, float width, float height, Color color, float alpha)
{
    renderer.Triangle(p.x - width, p.y, p.x, p.y - height, p.x + width, p.y,
                      color.r, color.g, color.b, alpha);
    renderer.Triangle(p.x - width, p.y, p.x + width, p.y, p.x, p.y + height,
                      color.r, color.g, color.b, alpha);
}

template <typename DamageNumbers, typename Project>
void DamagePopups(Game::SceneGraph& scene, Renderer& renderer, const DamageNumbers& numbers,
                  float scale, Project project)
{
    Performance::Scope scope("cpu.combat.damage_popups_sync_ms");
    for (const auto& number : numbers)
    {
        const float early = (std::min)(1.f, number.age / .18f);
        const float rise = number.age < .18f
                               ? 35.f * early + 8.f * std::sin(early * 3.14159265f)
                               : 35.f + 24.f * (number.age - .18f) / .67f;
        const float fade = (std::min)(1.f, (.85f - number.age) / .25f);
        const float size = (26.f + 8.f * (1.f - early)) * scale;
        const std::string label = std::to_string(number.amount);
        scene.Place(
            "damage/" + std::to_string(number.id),
            {number.position.x, number.position.y, 72.f + rise}, Game::RenderLayer::Overlay,
            [&renderer, project, size, fade, label](const Game::Actor&,
                                                     const Game::Transform& world)
            {
                const auto center = project(world);
                const float x = center.x - renderer.MeasureText(label, size) * .5f;
                renderer.Text(x + 2.f, center.y + 2.f, label, size, .12f, .06f, .18f, fade);
                renderer.Text(x, center.y, label, size, 1.f, .82f, .36f, fade);
            });
    }
}

template <typename Project>
void Recovery(Game::SceneGraph& scene, Renderer& renderer, Game::Actor& hero,
              const PlayerActions& actions, float elevation, float scale, Project project)
{
    if (actions.recoveryFlash <= 0)
    {
        return;
    }
    const float fade = actions.recoveryFlash / PlayerActions::RecoveryDuration;
    const Color tint = actions.manaRecovery ? Color{.46f, .80f, 1.f} : Color{.53f, 1.f, .67f};
    scene.Place("hero/recovery", {0, 0, elevation + 27}, Game::RenderLayer::Overlay,
                [&renderer, project, scale, fade, tint](const Game::Actor&, const Game::Transform& p)
                {
                    const auto center = project(p);
                    for (int i = 0; i < 8; ++i)
                    {
                        const float angle = i * .78539816f + (1.f - fade) * 1.8f;
                        auto point = center;
                        point.x += std::cos(angle) * 33 * scale;
                        point.y += (std::sin(angle) * 15 - (1.f - fade) * 38) * scale;
                        Spark(renderer, point, 5 * scale, 9 * scale, tint, fade);
                    }
                },
                &hero);
}

template <typename Project>
void Transformation(Game::SceneGraph& scene, Renderer& renderer, Game::Actor& hero,
                    float elevation, float scale, Project project)
{
    const float remaining = PlayerForm::TransformEffectRemaining();
    if (remaining <= 0)
    {
        return;
    }

    const float age = 1.f - remaining / PlayerForm::TransformEffectDuration;
    const float fade = (std::min)(1.f, remaining / .22f);
    const bool transforming = PlayerForm::Transformed();
    scene.Place("hero/transformation", {0, 0, elevation + 38.f}, Game::RenderLayer::Overlay,
                [&renderer, project, scale, age, fade, transforming](const Game::Actor&,
                                                                      const Game::Transform& p)
                {
                    const auto center = project(p);
                    const Color primary = transforming ? Color{1.f, .69f, .88f}
                                                       : Color{.66f, .79f, 1.f};
                    const Color secondary{1.f, .88f, .55f};
                    const float flash = (std::max)(0.f, 1.f - age * 6.f);
                    Spark(renderer, center, (9.f + flash * 20.f) * scale,
                          (13.f + flash * 28.f) * scale, primary, flash * .85f);

                    for (int i = 0; i < 12; ++i)
                    {
                        const float angle = i * .52359878f + age * 4.5f;
                        const float radius = (18.f + age * 38.f) * scale;
                        auto star = center;
                        star.x += std::cos(angle) * radius;
                        star.y += std::sin(angle) * radius * .55f - age * 30.f * scale;
                        Spark(renderer, star, (i % 3 == 0 ? 6.f : 3.f) * scale,
                              (i % 3 == 0 ? 11.f : 6.f) * scale,
                              i % 2 == 0 ? primary : secondary, fade * (1.f - age * .2f));
                    }
                },
                &hero);
}

template <typename Project>
void LevelUp(Game::SceneGraph& scene, Renderer& renderer, Game::Actor& hero, float remaining,
             float duration, float elevation, float scale, Project project)
{
    if (remaining <= 0)
    {
        return;
    }

    const float age = 1.f - remaining / duration;
    const float fade = (std::min)(1.f, remaining / .35f);
    scene.Place("hero/level_up_stars", {0, 0, elevation + 32.f}, Game::RenderLayer::Overlay,
                [&renderer, project, scale, age, fade](const Game::Actor&,
                                                        const Game::Transform& p)
                {
                    const auto center = project(p);
                    const float radius = (24.f + age * 54.f) * scale;
                    const Color gold{1.f, .82f, .35f};
                    const Color lilac{.83f, .66f, 1.f};

                    // A quick central flash makes the level change readable immediately.
                    const float flash = (std::max)(0.f, 1.f - age * 5.f);
                    Spark(renderer, center, (14.f + flash * 23.f) * scale,
                          (18.f + flash * 27.f) * scale, gold, flash * .65f);

                    for (int i = 0; i < 12; ++i)
                    {
                        const float angle = i * .52359878f + age * .9f;
                        auto star = center;
                        star.x += std::cos(angle) * radius;
                        star.y += (std::sin(angle) * radius * .48f - age * 26.f * scale);
                        Spark(renderer, star, (i % 3 == 0 ? 7.f : 4.f) * scale,
                              (i % 3 == 0 ? 12.f : 7.f) * scale,
                              i % 2 == 0 ? gold : lilac, fade * (1.f - age * .35f));
                    }

                    for (int i = 0; i < 6; ++i)
                    {
                        auto rising = center;
                        rising.x += std::sin(i * 2.3999632f) * (12.f + i * 6.f) * scale;
                        rising.y -= (age * (66.f + i * 9.f) + i * 4.f) * scale;
                        Spark(renderer, rising, 3.f * scale, 6.f * scale, lilac, fade * .75f);
                    }
                },
                &hero);
}

template <typename Combat, typename Project>
void Spells(Game::SceneGraph& scene, Renderer& renderer, const Combat& combat, float scale,
            Project project)
{
    if (combat.burst > 0)
    {
        const float fade = combat.burst / .65f;
        scene.Place("magic/star_burst", {combat.burstOrigin.x, combat.burstOrigin.y, 2},
                    Game::RenderLayer::Shadow,
                    [&renderer, project, scale, fade](const Game::Actor&, const Game::Transform& p)
                    {
                        const float radius = 3.f - 2.f * fade;
                        const Color gold{1.f, .82f, .38f};
                        for (int i = 0; i < 16; ++i)
                        {
                            const float angle = i * .39269908f;
                            const auto point = project(Game::Transform{p.x + radius * std::cos(angle),
                                                                      p.y + radius * std::sin(angle),
                                                                      p.z});
                            Spark(renderer, point, 11 * scale, 17 * scale, gold, fade);
                        }
                    });
    }
    if (combat.starfall > 0)
    {
        const float fade = combat.starfall / .65f;
        scene.Place("magic/starfall", {combat.starfallOrigin.x, combat.starfallOrigin.y, 4},
                    Game::RenderLayer::Overlay,
                    [&renderer, project, scale, fade](const Game::Actor&, const Game::Transform& p)
                    {
                        const auto center = project(p);
                        const Color violet{.75f, .65f, 1.f};
                        Spark(renderer, center, 54 * scale, 24 * scale, violet, fade * .7f);
                        for (int i = -2; i <= 2; ++i)
                        {
                            auto falling = center;
                            falling.x += i * 19 * scale;
                            falling.y -= (fade * 115 + std::abs(i) * 9) * scale;
                            Spark(renderer, falling, 7 * scale, 23 * scale, violet, fade);
                        }
                    });
    }
}
} // namespace CombatEffects
