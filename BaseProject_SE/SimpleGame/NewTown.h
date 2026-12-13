#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include "CharacterVisual.h"
#include "CombatEffects.h"
#include "CombatKeys.h"
#include "CombatVitals.h"
#include "GameInput.h"
#include "MainQuest.h"
#include "PrimitiveModels.h"
#include "QuestCombat.h"
#include "SceneGraph.h"
#include "WorldMonitor.h"

// A separate destination reached from the Starlight station ticket machine.
namespace NewTown
{
using Point = MainQuest::Point;
using Game::Actor;
using Game::RenderLayer;
using Game::Transform;
using Hunting::ModelId;

struct Color
{
    float r, g, b, a = 1.f;
};

struct Building
{
    const char* name;
    float x, y, width, depth;
    Color roof, wall;
};

struct Resident
{
    const char* name;
    const char* line;
    float x, y;
    ModelId model;
};

enum class QuestStep
{
    MeetResearcher,
    InspectMarket,
    InspectFountain,
    FightShadows,
    ReportResearcher,
    InspectTelescope,
    FightBoss,
    ClaimCore,
    ActivateGate,
    ExploreArchive,
    Complete
};

static constexpr std::array<Building, 6> buildings{{
    {"구름역", 4, 25, 6, 5, {.24f, .62f, .68f}, {.85f, .82f, .68f}},
    {"구름 시장", 6, 6, 8, 5, {.91f, .51f, .31f}, {.94f, .81f, .59f}},
    {"별 관측소", 21, 5, 7, 6, {.29f, .43f, .62f}, {.77f, .79f, .81f}},
    {"구름 진료소", 25, 19, 6, 5, {.39f, .72f, .59f}, {.92f, .88f, .76f}},
    {"노을 주택", 4, 17, 5, 5, {.91f, .62f, .38f}, {.85f, .76f, .67f}},
    {"바람 도서관", 18, 26, 8, 5, {.42f, .55f, .70f}, {.89f, .83f, .71f}},
}};

static constexpr std::array<Resident, 10> residents{{
    {"역무원 하린", "별빛역에서 온 티켓은 돌아갈 때도 사용할 수 있어요.", 11, 27,
     ModelId::Security_GuardView0},
    {"상인 태오", "구름 시장은 해 질 무렵 가장 북적여요.", 13, 13, ModelId::StoreClerk},
    {"학생 세라", "이 마을은 길이 광장을 감싸며 돌아가요.", 17, 16, ModelId::StudentIdle},
    {"연구원 보름", "관측소에서 악몽의 별빛을 추적하고 있어요.", 22, 13,
     ModelId::Jisoo},
    {"간호사 미르", "진료소는 광장 동쪽에 있어요.", 26, 25, ModelId::StoreClerk},
    {"도서관장 은우", "마법 기록은 도서관에 모아 두었어요.", 23, 24,
     ModelId::SchoolGuard},
    {"주민 나래", "노을 지붕 집을 지나면 역이 보여요.", 11, 19, ModelId::Yuna},
    {"주민 이든", "광장 분수 앞에서 친구를 기다리는 중이에요.", 16, 22,
     ModelId::StudentIdle},
    {"주민 다슬", "여기는 분홍 벚꽃보다 청록 가로수가 많아요.", 29, 15,
     ModelId::Jisoo},
    {"시장 손님 해나", "오늘은 시장에서 별 모양 과자를 팔아요.", 7, 14,
     ModelId::Yuna},
}};

static Renderer* graphics = nullptr;
static const Hunting::PrimitiveModels* models = nullptr;
static Game::SceneGraph scene;
static Point player{8, 30}, camera{8, 30}, facing{-.7071f, -.7071f};
static std::array<bool, 256> keys{};
static bool exitRequested = false, paused = true, moving = false;
static float clockTime = 0, walkFrame = 0, messageTime = 0;
static std::string message;
static int screenWidth = 1280, screenHeight = 800;
static QuestStep questStep = QuestStep::MeetResearcher;
static MainQuest::State encounter;
static MainQuest::Combat combat;
static bool questStarted = false, starMagicUnlocked = false, gateOpened = false;
static Point corePosition{25, 15};
static float levelUpTime = 0;

inline float Distance(Point a, Point b);
inline bool Walkable(Point p);

inline bool Fighting()
{
    return questStep == QuestStep::FightShadows || questStep == QuestStep::FightBoss;
}

inline const char* QuestTitle()
{
    return questStep <= QuestStep::ReportResearcher ? "6장 · 구름 시장의 사라진 별빛"
                                                    : "7장 · 관측소의 검은 밤";
}

inline const char* Objective()
{
    switch (questStep)
    {
    case QuestStep::MeetResearcher:
        return "목표 · 연구원 보름에게 시장의 이상 현상을 물어보세요.";
    case QuestStep::InspectMarket:
        return "목표 · 구름 시장의 검은 흔적을 조사하세요.";
    case QuestStep::InspectFountain:
        return "목표 · 광장 분수에서 별빛 반응을 확인하세요.";
    case QuestStep::FightShadows:
        return "목표 · 시장을 덮친 그림자 세 마리를 처치하세요. [J/K/L]";
    case QuestStep::ReportResearcher:
        return "목표 · 연구원 보름에게 조사 결과를 알리세요.";
    case QuestStep::InspectTelescope:
        return "목표 · 관측소 앞 별빛 망원경을 조사하세요.";
    case QuestStep::FightBoss:
        return "목표 · 관측소의 악몽을 처치하세요. 붉은 공격 예고를 피하세요.";
    case QuestStep::ClaimCore:
        return "목표 · 보스가 남긴 마력 코어를 회수하세요.";
    case QuestStep::ActivateGate:
        return "목표 · 별빛 마법으로 관측소 뒤 봉인 장치를 활성화하세요. [E]";
    case QuestStep::ExploreArchive:
        return "목표 · 새로 열린 관측소 뒤 기록 구역을 탐험하세요.";
    case QuestStep::Complete:
        return "구름 마을 사건 완료 · 별빛 장치 활성화 능력 해금";
    }
    return "";
}

inline Point ObjectivePosition()
{
    switch (questStep)
    {
    case QuestStep::MeetResearcher:
    case QuestStep::ReportResearcher:
        return {22, 13};
    case QuestStep::InspectMarket:
        return {14, 14};
    case QuestStep::InspectFountain:
        return {19, 19};
    case QuestStep::FightShadows:
    case QuestStep::FightBoss:
        return combat.enemies.empty() ? Point{24, 16} : combat.enemies.front().position;
    case QuestStep::InspectTelescope:
        return {28.5f, 12.5f};
    case QuestStep::ClaimCore:
        return corePosition;
    case QuestStep::ActivateGate:
        return {28.5f, 13.f};
    case QuestStep::ExploreArchive:
        return {31, 8};
    case QuestStep::Complete:
        return {8, 31};
    }
    return {8, 31};
}

inline void Say(const std::string& line)
{
    message = line;
    messageTime = 6.f;
}

inline void Award(int experience, int gold)
{
    const int previousHealth = encounter.progress.stats.maxHealth;
    const int previousMana = encounter.progress.stats.maxMana;
    const bool leveled = encounter.progress.Award(experience);
    encounter.progress.coins = (std::min)(1000000, encounter.progress.coins + gold);
    combat.health += encounter.progress.stats.maxHealth - previousHealth;
    combat.mana += encounter.progress.stats.maxMana - previousMana;
    if (leveled)
    {
        levelUpTime = 2.f;
    }
}

inline void StartFight(bool boss)
{
    encounter.active = true;
    encounter.step = boss ? MainQuest::Step::Boss : MainQuest::Step::Shadows;
    const float health = combat.health;
    const float mana = combat.mana;
    combat.Enter(encounter);
    combat.health = health;
    combat.mana = mana;
    combat.variedSkills = true;
    combat.advanceQuestOnDefeat = false;
    if (boss)
    {
        auto& enemy = combat.enemies.front();
        enemy.position = {25, 16};
        enemy.health = 210.f + encounter.progress.stats.level * 20.f;
        enemy.enhancedBossMaxHealth = enemy.health;
        enemy.kind = 8;
        questStep = QuestStep::FightBoss;
        Say("관측소의 악몽: 별빛을 모두 삼켜 버리겠다!");
    }
    else
    {
        for (size_t i = 0; i < combat.enemies.size(); ++i)
        {
            auto& enemy = combat.enemies[i];
            enemy.position = {13.f + float(i) * 3.f, 18.f + float(i % 2) * 4.f};
            enemy.health = 30.f + encounter.progress.stats.level * 7.f;
            enemy.kind = i == 0 ? 1 : i == 1 ? 5 : 8;
        }
        questStep = QuestStep::FightShadows;
        Say("시장과 광장에 그림자가 나타났습니다! [J] 공격 · [K/L] 스킬");
    }
}

inline void Interact()
{
    if (Distance(player, ObjectivePosition()) < 2.5f)
    {
        switch (questStep)
        {
        case QuestStep::MeetResearcher:
            questStep = QuestStep::InspectMarket;
            Say("보름: 시장에서 별빛이 사라졌어. 검은 흔적을 먼저 살펴봐 줘.");
            return;
        case QuestStep::InspectMarket:
            questStep = QuestStep::InspectFountain;
            Say("시장 진열대에 차가운 검은 가루가 남아 있어요. 광장 분수로 이어집니다.");
            return;
        case QuestStep::InspectFountain:
            StartFight(false);
            return;
        case QuestStep::ReportResearcher:
            Award(25, 80);
            encounter.progress.potions = (std::min)(99, encounter.progress.potions + 1);
            questStep = QuestStep::InspectTelescope;
            Say("6장 완료 · 경험치 +25 · 골드 +80 · 체력 물약 +1. 관측소를 조사하세요.");
            return;
        case QuestStep::InspectTelescope:
            StartFight(true);
            return;
        case QuestStep::ClaimCore:
            Award(45, 150);
            ++encounter.progress.crystals;
            ++encounter.progress.skillPoints;
            starMagicUnlocked = true;
            questStep = QuestStep::ActivateGate;
            Say("7장 보상 · 경험치 +45 · 골드 +150 · 마력 코어 · 스킬 포인트 +1. "
                "별빛 장치 활성화가 기본 해금되었습니다!");
            return;
        case QuestStep::ActivateGate:
            gateOpened = true;
            questStep = QuestStep::ExploreArchive;
            Say("별빛 마법이 봉인 장치에 닿자 기록 구역의 문이 열렸습니다.");
            return;
        case QuestStep::ExploreArchive:
            Award(15, 0);
            encounter.progress.manaPotions =
                (std::min)(99, encounter.progress.manaPotions + 2);
            questStep = QuestStep::Complete;
            Say("봉인 기록: 악몽은 지구 곳곳의 별빛 장치를 노립니다. "
                "경험치 +15 · 마나 물약 +2");
            return;
        default:
            break;
        }
    }
    for (const auto& resident : residents)
    {
        if (Distance(player, {resident.x, resident.y}) < 2.3f)
        {
            Say(std::string(resident.name) + ": " + resident.line);
            break;
        }
    }
}

inline float Scale()
{
    return (std::min)(screenWidth / 1280.f, screenHeight / 800.f);
}

inline Point Screen(float x, float y)
{
    return {(screenWidth - 1280 * Scale()) * .5f + x * Scale(),
            (screenHeight - 800 * Scale()) * .5f + y * Scale()};
}

inline Point Project(Transform p)
{
    const float x = p.x - camera.x, y = p.y - camera.y;
    return Screen(640 + (x - y) * 32, 430 + (x + y) * 16 - p.z);
}

inline void Quad(Point a, Point b, Point c, Point d, Color color)
{
    graphics->Triangle(a.x, a.y, b.x, b.y, c.x, c.y, color.r, color.g, color.b, color.a);
    graphics->Triangle(a.x, a.y, c.x, c.y, d.x, d.y, color.r, color.g, color.b, color.a);
}

inline void Ground(Transform p, float width, float depth, Color color)
{
    Quad(Project(p), Project({p.x + width, p.y, p.z}),
         Project({p.x + width, p.y + depth, p.z}), Project({p.x, p.y + depth, p.z}), color);
}

inline void Cuboid(Transform p, float width, float depth, float height, Color roof, Color wall)
{
    Quad(Project({p.x, p.y + depth, p.z}), Project({p.x + width, p.y + depth, p.z}),
         Project({p.x + width, p.y + depth, p.z + height}),
         Project({p.x, p.y + depth, p.z + height}), wall);
    Quad(Project({p.x + width, p.y, p.z}), Project({p.x + width, p.y + depth, p.z}),
         Project({p.x + width, p.y + depth, p.z + height}),
         Project({p.x + width, p.y, p.z + height}), wall);
    Ground({p.x - .4f, p.y - .4f, p.z + height}, width + .8f, depth + .8f, roof);
    const float front = p.y + depth + .02f;
    const Color glass{.27f, .52f, .58f};
    for (int i = 0; i < 2; ++i)
    {
        const float x = p.x + 1.f + i * (width - 2.f);
        Quad(Project({x - .35f, front, p.z + 22}),
             Project({x + .35f, front, p.z + 22}),
             Project({x + .35f, front, p.z + 32}),
             Project({x - .35f, front, p.z + 32}), glass);
    }
    const float door = p.x + width * .5f;
    Quad(Project({door - .5f, front + .01f, p.z}),
         Project({door + .5f, front + .01f, p.z}),
         Project({door + .5f, front + .01f, p.z + 18}),
         Project({door - .5f, front + .01f, p.z + 18}),
         {.34f, .44f, .43f});
}

inline void Model(Transform p, ModelId id, Point look)
{
    const Point screen = Project(p);
    graphics->DrawModel(models->GetFacing(id, look.x, look.y), screen.x, screen.y,
                        p.scale * Scale(), p.scale * Scale());
}

inline float Distance(Point a, Point b)
{
    return std::hypot(a.x - b.x, a.y - b.y);
}

inline bool Walkable(Point p)
{
    if (p.x < 1 || p.x > 33 || p.y < 1 || p.y > 33)
    {
        return false;
    }
    if (!gateOpened && p.x >= 29.f && p.y < 12.f)
    {
        return false;
    }
    for (const auto& building : buildings)
    {
        if (p.x > building.x - .5f && p.x < building.x + building.width + .5f &&
            p.y > building.y - .5f && p.y < building.y + building.depth + .5f)
        {
            return false;
        }
    }
    return true;
}

inline void Open(Renderer& renderer, const Hunting::PrimitiveModels& visualModels,
                 const Rpg::Progress& progress)
{
    graphics = &renderer;
    models = &visualModels;
    player = camera = {8, 32};
    facing = {-.7071f, -.7071f};
    paused = false;
    exitRequested = false;
    moving = false;
    keys.fill(false);
    if (!questStarted)
    {
        encounter.active = true;
        encounter.progress = progress;
        encounter.step = MainQuest::Step::Shadows;
        combat.health = float(progress.stats.maxHealth);
        combat.mana = float(progress.stats.maxMana);
        questStarted = true;
    }
    else
    {
        encounter.progress.SyncGrowth(progress);
        encounter.progress.potions = progress.potions;
        encounter.progress.manaPotions = progress.manaPotions;
        if (combat.Dead() && Fighting())
        {
            combat.health = float(encounter.progress.stats.maxHealth);
            combat.mana = float(encounter.progress.stats.maxMana);
            StartFight(questStep == QuestStep::FightBoss);
        }
    }
    Say("구름 마을에 도착했습니다. 연구원 보름에게 [E]로 말을 걸어 보세요.");
    scene.Clear();
}

inline void Pause()
{
    paused = true;
    keys.fill(false);
}

inline void Resize(int width, int height)
{
    screenWidth = width;
    screenHeight = height;
}

inline void Key(unsigned char key, bool down)
{
    const bool pressed = down && !keys[key];
    keys[key] = down;
    if (!pressed)
    {
        return;
    }
    if (key == 27)
    {
        paused = !paused;
        keys.fill(false);
    }
    if (paused)
    {
        return;
    }
    if (combat.Dead())
    {
        if (key == CombatKeys::Retry && Fighting())
        {
            combat.health = float(encounter.progress.stats.maxHealth);
            combat.mana = float(encounter.progress.stats.maxMana);
            player = camera = {15, 22};
            StartFight(questStep == QuestStep::FightBoss);
        }
        else if (key == CombatKeys::ReturnToTown)
        {
            exitRequested = true;
        }
        return;
    }
    if (key == 'e')
    {
        if (Distance(player, {8, 31}) < 2.5f)
        {
            exitRequested = true;
            return;
        }
        Interact();
    }
    else if (key == CombatKeys::Burst && Fighting())
    {
        combat.Burst(player, encounter);
    }
    else if (key == CombatKeys::Starfall && Fighting())
    {
        combat.Starfall(player, facing, encounter, Walkable);
    }
    else if (key == CombatKeys::HealthPotion)
    {
        combat.UsePotion(encounter);
    }
    else if (key == CombatKeys::ManaPotion)
    {
        combat.actions.UseManaPotion(combat.mana, float(encounter.progress.stats.maxMana),
                                     encounter.progress.manaPotions);
    }
    else if (starMagicUnlocked && (key == '1' || key == '2'))
    {
        const int previousMana = encounter.progress.stats.maxMana;
        if (encounter.progress.SpendSkillPoint(key == '1' ? 1 : 2))
        {
            combat.mana += encounter.progress.stats.maxMana - previousMana;
            Say(key == '1' ? "스킬 습득 · 별빛 탄 공격력 +3"
                           : "스킬 습득 · 마나 수련으로 최대 마나 +5");
        }
    }
}

inline void Update(float dt)
{
    if (paused)
    {
        return;
    }
    Performance::Scope scope("cpu.new_town.update_ms");
    clockTime += dt;
    messageTime -= dt;
    levelUpTime -= dt;
    if (combat.Dead())
    {
        return;
    }
    const float horizontal = float(keys['d']) - float(keys['a']);
    const float vertical = float(keys['s']) - float(keys['w']);
    const float length = std::hypot(horizontal, vertical);
    moving = length > 0;
    if (moving)
    {
        facing = {(horizontal + vertical) / (length * 1.41421356f),
                  (vertical - horizontal) / (length * 1.41421356f)};
        const float speed = (GameInput::SprintHeld() ? 7.f : 4.f) * dt;
        const Point next{player.x + facing.x * speed, player.y + facing.y * speed};
        if (Walkable({next.x, player.y}))
        {
            player.x = next.x;
        }
        if (Walkable({player.x, next.y}))
        {
            player.y = next.y;
        }
        walkFrame += dt * 9.f;
    }
    if (Fighting())
    {
        combat.Update(dt, player, encounter, Walkable);
        if (keys[CombatKeys::Attack])
        {
            combat.Attack(player, facing, encounter, 0.f, Walkable);
        }
        const bool defeated = !combat.enemies.empty() &&
                              std::all_of(combat.enemies.begin(), combat.enemies.end(),
                                          [](const MainQuest::Enemy& enemy)
                                          {
                                              return enemy.health <= 0;
                                          });
        if (defeated)
        {
            if (questStep == QuestStep::FightBoss)
            {
                corePosition = combat.enemies.front().position;
                questStep = QuestStep::ClaimCore;
                Say("관측소의 악몽을 물리쳤습니다. 남겨진 마력 코어를 회수하세요.");
            }
            else
            {
                questStep = QuestStep::ReportResearcher;
                Say("그림자를 모두 물리쳤습니다. 연구원 보름에게 보고하세요.");
            }
        }
    }
    else
    {
        combat.actions.Update(dt, combat.mana, float(encounter.progress.stats.maxMana));
    }
    const float blend = (std::min)(1.f, dt * 7.f);
    camera.x += (player.x - camera.x) * blend;
    camera.y += (player.y - camera.y) * blend;
}

inline void Draw()
{
    Performance::Scope scope("cpu.new_town.draw_ms");
    scene.BeginSync();
    scene.Place("ground", {}, RenderLayer::Background, [](const Actor&, const Transform& p)
                {
                    Ground(p, 34, 34, {.64f, .79f, .69f});
                    Ground({12, 12}, 11, 11, {.91f, .83f, .66f});
                    Ground({7, 0}, 2.5f, 34, {.76f, .73f, .66f});
                    Ground({0, 15}, 34, 2.5f, {.76f, .73f, .66f});
                    Ground({15, 12}, 2.5f, 22, {.76f, .73f, .66f});
                });
    scene.Place("plaza/fountain", {17, 17}, RenderLayer::World,
                [](const Actor&, const Transform& p)
                {
                    Cuboid(p, 2, 2, 8, {.27f, .67f, .73f}, {.64f, .72f, .70f});
                });
    scene.Place("archive/gate", {29, 11}, RenderLayer::World,
                [](const Actor&, const Transform& p)
                {
                    Cuboid(p, .8f, 2.f, gateOpened ? 6.f : 38.f,
                           gateOpened ? Color{.52f, .81f, .89f}
                                             : Color{.24f, .29f, .48f},
                           {.35f, .43f, .57f});
                });
    scene.Place("archive/device", {31, 8, 1}, RenderLayer::World,
                [](const Actor&, const Transform& p)
                {
                    Cuboid(p, 1.f, 1.f, 18.f, {.73f, .85f, .98f}, {.34f, .55f, .69f});
                });
    if (questStep != QuestStep::Complete)
    {
        scene.Place("archive/record", {31.5f, 8.5f, 21}, RenderLayer::World,
                    [](const Actor&, const Transform& p)
                    {
                        Model(p, ModelId::Book, {1, 0});
                    });
    }
    if (questStep == QuestStep::InspectMarket)
    {
        scene.Place("market/clue", {14, 14, 8, .55f}, RenderLayer::World,
                    [](const Actor&, const Transform& p)
                    {
                        Model(p, ModelId::BlackFragment, {1, 0});
                    });
    }
    scene.Place("observatory/telescope", {28.5f, 12.5f}, RenderLayer::World,
                [](const Actor&, const Transform& p)
                {
                    Cuboid(p, .7f, .7f, 29.f, {.76f, .86f, .97f}, {.34f, .48f, .66f});
                });
    for (int i = 0; i < 4; ++i)
    {
        const Point seat = i < 2 ? Point{13.f + i * 8.f, 13.f}
                                   : Point{13.f + (i - 2) * 8.f, 22.f};
        scene.Place("plaza/bench/" + std::to_string(i), {seat.x, seat.y},
                    RenderLayer::World,
                    [](const Actor&, const Transform& p)
                    {
                        Model(p, ModelId::Bench, {1, 0});
                    });
    }
    for (size_t i = 0; i < buildings.size(); ++i)
    {
        const auto building = buildings[i];
        scene.Place("building/" + std::to_string(i), {building.x, building.y},
                    RenderLayer::World, [building](const Actor&, const Transform& p)
                    {
                        Cuboid(p, building.width, building.depth, 42, building.roof,
                               building.wall);
                    });
        scene.Place("building/label/" + std::to_string(i),
                    {building.x + building.width * .5f, building.y + building.depth, 68},
                    RenderLayer::Overlay, [building](const Actor&, const Transform& p)
                    {
                        const Point s = Project(p);
                        graphics->Nameplate(s.x, s.y, building.name, 15 * Scale());
                    });
    }
    for (int i = 0; i < 12; ++i)
    {
        const float x = i % 2 ? 29.f : 3.f;
        const float y = 3.f + i * 2.5f;
        scene.Place("tree/" + std::to_string(i), {x, y}, RenderLayer::World,
                    [](const Actor&, const Transform& p)
                    {
                        Model(p, ModelId::TreeB, {1, 0});
                    });
    }
    for (size_t i = 0; i < residents.size(); ++i)
    {
        const auto resident = residents[i];
        scene.Place("resident/" + std::to_string(i), {resident.x, resident.y},
                    RenderLayer::World, [resident](const Actor&, const Transform& p)
                    {
                        Model(p, resident.model, {player.x - p.x, player.y - p.y});
                    });
        scene.Place("resident/name/" + std::to_string(i),
                    {resident.x, resident.y, 64}, RenderLayer::Overlay,
                    [resident](const Actor&, const Transform& p)
                    {
                        const Point s = Project(p);
                        graphics->Nameplate(s.x, s.y, resident.name, 14 * Scale());
                    });
    }
    auto& hero = scene.Place("hero", {player.x, player.y}, RenderLayer::World,
                [](const Actor&, const Transform& p)
                {
                    const ModelId frame = static_cast<ModelId>(
                        CharacterVisual::FrameIndex(combat.cast, moving, walkFrame));
                    Model(p, frame, facing);
                });
    CombatEffects::Spells(scene, *graphics, combat, Scale(), Project);
    CombatEffects::DamagePopups(scene, *graphics, combat.damageNumbers, Scale(), Project);
    CombatEffects::Recovery(scene, *graphics, hero, combat.actions, 0.f, Scale(), Project);
    CombatEffects::LevelUp(scene, *graphics, hero, levelUpTime, 2.f, 0.f, Scale(), Project);
    if (Fighting())
    {
        for (size_t i = 0; i < combat.poisonZones.size(); ++i)
        {
            const auto poison = combat.poisonZones[i];
            scene.Place("enemy/poison/" + std::to_string(i),
                        {poison.position.x, poison.position.y, 2}, RenderLayer::Shadow,
                        [poison](const Actor&, const Transform& p)
                        {
                            Ground({p.x - 1.f, p.y - 1.f, p.z}, 2.f, 2.f,
                                   poison.age < MonsterSkills::Poison::Warning
                                       ? Color{.93f, .42f, .27f, .5f}
                                       : Color{.53f, .79f, .28f, .55f});
                        });
        }
        for (size_t i = 0; i < combat.hostileShots.size(); ++i)
        {
            const auto shot = combat.hostileShots[i];
            scene.Place("enemy/projectile/" + std::to_string(i),
                        {shot.position.x, shot.position.y, 24}, RenderLayer::World,
                        [](const Actor&, const Transform& p)
                        {
                            const Point s = Project(p);
                            const float radius = 9 * Scale();
                            graphics->Triangle(s.x, s.y - radius, s.x - radius, s.y + radius,
                                               s.x + radius, s.y + radius,
                                               .92f, .26f, .51f, .95f);
                        });
        }
        for (size_t i = 0; i < combat.enemies.size(); ++i)
        {
            const auto enemy = combat.enemies[i];
            if (enemy.health <= 0)
            {
                continue;
            }
            scene.Place("enemy/" + std::to_string(i),
                        {enemy.position.x, enemy.position.y, 0, enemy.boss ? 1.3f : 1.f},
                        RenderLayer::World, [enemy](const Actor&, const Transform& p)
                        {
                            if (enemy.boss)
                            {
                                Model(p, ModelId::ShadowEater, enemy.facing);
                            }
                            else
                            {
                                Model(p, MonsterAnimation::FacingModel(
                                             enemy.kind, clockTime, enemy.attackMotion,
                                             enemy.facing.x, enemy.facing.y), enemy.facing);
                            }
                        });
            if (enemy.boss && enemy.phase == 1)
            {
                const Point warning = enemy.pattern == 0 ? enemy.position : enemy.aim;
                scene.Place("enemy/warning", {warning.x, warning.y, 2},
                            RenderLayer::Shadow, [](const Actor&, const Transform& p)
                            {
                                Ground({p.x - 1.2f, p.y - 1.2f, p.z}, 2.4f, 2.4f,
                                       {.98f, .22f, .31f, .55f});
                            });
            }
        }
    }
    if (!Fighting() && questStep != QuestStep::Complete)
    {
        const Point target = ObjectivePosition();
        const bool near = Distance(player, target) < 2.5f;
        scene.Place("quest/target", {target.x, target.y, 2}, RenderLayer::Objective,
                    [near](const Actor&, const Transform& p)
                    {
                        const Point s = Project(p);
                        graphics->Nameplate(s.x, s.y, near ? "[E] 조사" : "목표", 18 * Scale(),
                                            1, .9f, .6f, true);
                    });
        if (questStep == QuestStep::ClaimCore)
        {
            scene.Place("quest/core", {target.x, target.y, 30, .8f}, RenderLayer::World,
                        [](const Actor&, const Transform& p)
                        {
                            Model(p, ModelId::Crystal, {1, 0});
                        });
        }
    }
    scene.Place("return/marker", {8, 31, 2}, RenderLayer::Objective,
                [](const Actor&, const Transform& p)
                {
                    const Point s = Project(p);
                    graphics->Nameplate(s.x, s.y, "별빛역으로 [E]", 18 * Scale(),
                                        1, .90f, .62f, true);
                });
    scene.EndSync();
    graphics->BeginWorld();
    scene.Render(RenderLayer::Background, RenderLayer::Overlay);
    graphics->EndWorld(clockTime);
    scene.Render(RenderLayer::Objective, RenderLayer::UserInterface);
    const Point title = Screen(35, 48);
    graphics->Text(title.x, title.y, QuestTitle(), 23 * Scale(),
                   .98f, .91f, .75f);
    const Point objective = Screen(35, 81);
    graphics->Text(objective.x, objective.y, Objective(), 17 * Scale(),
                   .98f, .88f, .61f);
    const Point status = Screen(35, 112);
    const std::string statusLine = "레벨 " + std::to_string(encounter.progress.stats.level) +
                                   " · 경험치 " +
                                   std::to_string(encounter.progress.ExperienceInLevel()) +
                                   " · 골드 " + std::to_string(encounter.progress.coins) +
                                   " · 스킬 포인트 " +
                                   std::to_string(encounter.progress.skillPoints);
    graphics->Text(status.x, status.y, statusLine, 16 * Scale(), .90f, .92f, .96f);
    if (starMagicUnlocked && encounter.progress.skillPoints > 0)
    {
        const Point choices = Screen(200, 596);
        graphics->Text(choices.x, choices.y,
                       "스킬 선택 · [1] 별빛 탄 공격력 +3  [2] 최대 마나 +5",
                       18 * Scale(), .99f, .88f, .61f);
    }
    if (questStep == QuestStep::FightBoss && !combat.enemies.empty())
    {
        const auto& boss = combat.enemies.front();
        const float ratio = (std::max)(0.f, boss.health / boss.enhancedBossMaxHealth);
        Quad(Screen(450, 155), Screen(830, 155), Screen(830, 168), Screen(450, 168),
             {.15f, .14f, .22f});
        Quad(Screen(450, 155), Screen(450 + 380 * ratio, 155),
             Screen(450 + 380 * ratio, 168), Screen(450, 168), {.93f, .36f, .58f});
        const Point bossLabel = Screen(505, 147);
        graphics->Text(bossLabel.x, bossLabel.y, "관측소의 악몽", 16 * Scale(),
                       1, .82f, .86f);
    }
    CombatVitals::Draw(*graphics, screenWidth, screenHeight, combat.health, combat.mana,
                       encounter.progress);
    if (messageTime > 0)
    {
        const Point note = Screen(200, 707);
        graphics->Text(note.x, note.y, message, 17 * Scale(), 1, .95f, .83f);
    }
    if (combat.Dead())
    {
        const Point note = Screen(390, 420);
        graphics->Text(note.x, note.y,
                       "쓰러졌습니다 · [E] 다시 도전 · [M] 별빛역으로", 20 * Scale(),
                       1, .79f, .83f);
    }
    graphics->Flush();
}

inline bool ConsumeExit()
{
    const bool result = exitRequested;
    exitRequested = false;
    return result;
}

inline const Rpg::Progress& Progress()
{
    return encounter.progress;
}

inline void SyncGrowth(const Rpg::Progress& progress)
{
    const int previousHealth = encounter.progress.stats.maxHealth;
    const int previousMana = encounter.progress.stats.maxMana;
    encounter.progress.SyncGrowth(progress);
    combat.health += encounter.progress.stats.maxHealth - previousHealth;
    combat.mana += encounter.progress.stats.maxMana - previousMana;
}

inline void SetMonitorSupplies(const Rpg::Progress& progress)
{
    encounter.progress.coins = progress.coins;
    encounter.progress.potions = progress.potions;
    encounter.progress.manaPotions = progress.manaPotions;
}

inline void ResetForMonitor(int stage = 0)
{
    questStarted = false;
    questStep = stage >= 2 ? QuestStep::Complete
                : stage == 1 ? QuestStep::InspectTelescope
                             : QuestStep::MeetResearcher;
    starMagicUnlocked = stage >= 2;
    gateOpened = stage >= 2;
    combat = MainQuest::Combat{};
    scene.Clear();
}

inline WorldMonitor::Scene MonitorSnapshot(bool questComplete, bool ticketOwned)
{
    WorldMonitor::Scene snapshot;
    snapshot.id = "new_town";
    snapshot.name = "구름 마을";
    snapshot.paused = paused;
    snapshot.objective = !questComplete ? "5장 별빛역 사건 완료 후 개방"
                         : !ticketOwned ? "별빛역 승차권 발매기에서 100골드 티켓 구매"
                                        : Objective();
    WorldMonitor::Town town;
    town.id = "cloud_town";
    town.name = "구름 마을";
    town.population = int(residents.size());
    town.atmosphere = Fighting() ? "악몽 경보 · 주민 대피 중"
                      : starMagicUnlocked ? "별빛 장치 복구 · 안정"
                                          : "밝은 시장 · 관측소에서 악몽 경계";
    town.disposition = "새 방문객에게 호의적 (설정값)";
    town.rumors = {"관측소가 악몽의 별빛을 추적하고 있습니다.",
                   "구름 시장의 별 모양 과자가 인기입니다."};
    snapshot.towns.push_back(town);
    for (size_t i = 0; i < residents.size(); ++i)
    {
        const auto& resident = residents[i];
        snapshot.npcs.push_back({"cloud_resident_" + std::to_string(i), resident.name,
                                 Distance(player, {resident.x, resident.y}) < 2.3f
                                     ? "대화 가능" : "마을 생활 중",
                                 resident.x, resident.y, 0, true});
    }
    for (const auto& enemy : combat.enemies)
    {
        enemy.health > 0 && Fighting() ? ++snapshot.mobsAlive : ++snapshot.mobsDead;
    }
    return snapshot;
}
} // namespace NewTown
