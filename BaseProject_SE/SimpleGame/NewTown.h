#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include "CharacterVisual.h"
#include "CombatEffects.h"
#include "CombatKeys.h"
#include "CombatVitals.h"
#include "BuildingVisuals.h"
#include "MagicalTheme.h"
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
using MainQuest::Distance;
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
    {"별 관측소", 21, 1, 7, 4, {.29f, .43f, .62f}, {.77f, .79f, .81f}},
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
static bool exitRequested = false, huntingRequested = false, paused = true, moving = false;
static float clockTime = 0, walkFrame = 0, messageTime = 0;
static constexpr float arenaFadeDuration = .4f;
static float arenaFadeTime = 0;
static bool arenaEntryPending = false, arenaBossPending = false;
static std::string message;
static std::string speaker;
enum class Interior { Outside, Station, Market, Clinic, AmusementPark };
static Interior interior = Interior::Outside;
static bool shopOpen = false;
static Point interiorReturn{};
static constexpr Point interiorExit{8, 14};
static constexpr Point serviceDesk{8, 5};
static constexpr Point parkEntrance{18, 3.5f};
static constexpr Point huntingEntrance{33.3f, 16.4f};
static constexpr Point parkExit{16, 28};
static constexpr Point parkAttendant{12, 25};
static constexpr Point parkTicketBooth{8, 20};
static constexpr Point parkCarousel{16, 10};
enum class ParkStep
{
    MeetAttendant,
    InspectTickets,
    FightVisitors,
    InspectCarousel,
    FightCarousel,
    ClaimCore,
    ReportAttendant,
    Complete
};
static ParkStep parkStep = ParkStep::MeetAttendant;
static Point parkCore{};
static Point arenaReturn{28.5f, 12.5f};
static int screenWidth = 1280, screenHeight = 800;
static std::array<std::vector<Renderer::ModelVertex>, 6> buildingMeshes;
static std::array<float, 6> buildingScales{};
static constexpr std::array<int, 6> buildingStyles{{3, 5, 8, 1, 0, 2}};
static constexpr size_t observatoryIndex = 2;
static QuestStep questStep = QuestStep::MeetResearcher;
static MainQuest::State encounter;
static MainQuest::Combat combat;
static constexpr std::array<int, 5> fountainKinds{2, 5, 8, 6, 7};
static constexpr std::array<int, 5> fountainAssets{1, 2, 3, 1, 3};
static std::array<float, fountainKinds.size()> enemyTravel{};
static std::array<bool, fountainKinds.size()> enemyMoving{};
static bool questStarted = false, starMagicUnlocked = false, gateOpened = false;
static Point corePosition{25, 15};
static float levelUpTime = 0;

inline bool Walkable(Point p);

inline bool Fighting()
{
    return questStep == QuestStep::FightShadows || questStep == QuestStep::FightBoss ||
           parkStep == ParkStep::FightVisitors || parkStep == ParkStep::FightCarousel;
}

inline bool ParkFighting()
{
    return parkStep == ParkStep::FightVisitors || parkStep == ParkStep::FightCarousel;
}

inline const char* ParkObjective()
{
    switch (parkStep)
    {
    case ParkStep::MeetAttendant: return "목표 · 안내원에게 사라진 손님 이야기를 들으세요.";
    case ParkStep::InspectTickets: return "목표 · 매표소의 검은 티켓을 조사하세요.";
    case ParkStep::FightVisitors: return "목표 · 악몽에 물든 놀이공원 몬스터를 처치하세요.";
    case ParkStep::InspectCarousel: return "목표 · 중앙 회전목마의 이상한 소리를 조사하세요.";
    case ParkStep::FightCarousel: return "목표 · 악몽의 회전목마를 처치하세요.";
    case ParkStep::ClaimCore: return "목표 · 회전목마가 남긴 마력 코어를 회수하세요.";
    case ParkStep::ReportAttendant: return "목표 · 안내원에게 안전해졌다고 알리세요.";
    case ParkStep::Complete: return "놀이공원 사건 완료 · 구름 마을로 돌아갈 수 있습니다.";
    }
    return "";
}

inline Point ParkObjectivePosition()
{
    switch (parkStep)
    {
    case ParkStep::MeetAttendant:
    case ParkStep::ReportAttendant: return parkAttendant;
    case ParkStep::InspectTickets: return parkTicketBooth;
    case ParkStep::InspectCarousel: return parkCarousel;
    case ParkStep::ClaimCore: return parkCore;
    default: return parkExit;
    }
}

inline const char* QuestTitle()
{
    return parkStep == ParkStep::Complete ? "8장 완료 · 멈춘 놀이공원의 비밀"
           : questStep <= QuestStep::ReportResearcher ? "6장 · 구름 시장의 사라진 별빛"
                                                    : "7장 · 관측소의 검은 밤";
}

inline const char* Objective()
{
    if (parkStep == ParkStep::Complete)
    {
        return "놀이공원 사건 완료 · 구름 숲 사냥터를 탐험하세요.";
    }
    switch (questStep)
    {
    case QuestStep::MeetResearcher:
        return "목표 · 연구원 보름에게 시장의 이상 현상을 물어보세요.";
    case QuestStep::InspectMarket:
        return "목표 · 구름 시장의 검은 흔적을 조사하세요.";
    case QuestStep::InspectFountain:
        return "목표 · 광장 분수에서 별빛 반응을 확인하세요.";
    case QuestStep::FightShadows:
        return "격리 구역 · 몬스터 다섯 마리를 처치하세요. [J/K/L]";
    case QuestStep::ReportResearcher:
        return "목표 · 연구원 보름에게 조사 결과를 알리세요.";
    case QuestStep::InspectTelescope:
        return "목표 · 관측소 앞 별빛 망원경을 조사하세요.";
    case QuestStep::FightBoss:
        return "격리 구역 · 관측소의 악몽을 처치하세요. 붉은 공격 예고를 피하세요.";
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
        return {18.f, 20.7f};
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
        return {31.5f, 8.5f};
    case QuestStep::Complete:
        return {8, 31};
    }
    return {8, 31};
}

inline bool InArena()
{
    return questStep == QuestStep::FightShadows || questStep == QuestStep::FightBoss ||
           questStep == QuestStep::ClaimCore;
}

inline void Say(const std::string& line)
{
    speaker.clear();
    message = line;
    messageTime = 6.f;
}

inline void Speak(const std::string& name, const std::string& line)
{
    Say(line);
    speaker = name;
    moving = false;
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
    PlayerForm::Transformed() = true;
    if (!Fighting())
    {
        arenaReturn = player;
    }
    player = camera = {18, 26};
    moving = false;
    keys.fill(false);
    encounter.active = true;
    encounter.step = boss ? MainQuest::Step::Boss : MainQuest::Step::Shadows;
    const float health = combat.health;
    const float mana = combat.mana;
    combat.Enter(encounter);
    enemyTravel.fill(0.f);
    enemyMoving.fill(false);
    combat.health = health;
    combat.mana = mana;
    combat.variedSkills = true;
    combat.distinctCloseRangeSkills = !boss;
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
        constexpr std::array<Point, fountainKinds.size()> positions{{
            {12, 18}, {16, 16}, {22, 17}, {15, 22}, {25, 21}
        }};
        combat.enemies.resize(fountainKinds.size());
        for (size_t i = 0; i < combat.enemies.size(); ++i)
        {
            auto& enemy = combat.enemies[i];
            enemy.position = positions[i];
            enemy.health = 26.f + encounter.progress.stats.level * 7.f;
            enemy.kind = fountainKinds[i];
            enemy.timer = .35f + .35f * float(i);
        }
        questStep = QuestStep::FightShadows;
        Say("격리 구역에 그림자가 나타났습니다! [J] 공격 · [K/L] 스킬");
    }
}

inline void StartParkFight(bool boss)
{
    PlayerForm::Transformed() = true;
    encounter.active = true;
    encounter.step = boss ? MainQuest::Step::Boss : MainQuest::Step::Shadows;
    const float health = combat.health;
    const float mana = combat.mana;
    combat.Enter(encounter);
    combat.health = health;
    combat.mana = mana;
    combat.variedSkills = true;
    combat.distinctCloseRangeSkills = !boss;
    combat.advanceQuestOnDefeat = false;
    enemyTravel.fill(0.f);
    enemyMoving.fill(false);
    moving = false;
    keys.fill(false);
    if (boss)
    {
        player = camera = {16, 16};
        facing = {0, -1};
        auto& enemy = combat.enemies.front();
        enemy.position = parkCarousel;
        enemy.health = 300.f + encounter.progress.stats.level * 25.f;
        enemy.enhancedBossMaxHealth = enemy.health;
        enemy.carouselBoss = true;
        enemy.kind = 8;
        parkStep = ParkStep::FightCarousel;
        Say("악몽의 회전목마: 파란 방어 중에는 피해가 줄어듭니다. "
            "공격 직후 황금빛 빈틈을 노리세요!");
    }
    else
    {
        constexpr std::array<Point, 4> positions{{{11, 16}, {20, 15}, {22, 22}, {13, 21}}};
        constexpr std::array<int, 4> kinds{1, 5, 7, 1};
        combat.enemies.resize(positions.size());
        for (size_t i = 0; i < positions.size(); ++i)
        {
            auto& enemy = combat.enemies[i];
            enemy.position = positions[i];
            enemy.kind = kinds[i];
            enemy.health = 38.f + encounter.progress.stats.level * 6.f;
            enemy.timer = .4f + .3f * float(i);
        }
        parkStep = ParkStep::FightVisitors;
        Say("풍선 임프, 티켓 미믹, 태엽 인형이 길을 막았습니다!");
    }
}

inline void InteractPark()
{
    if (ParkFighting() || Distance(player, ParkObjectivePosition()) >= 2.5f)
    {
        return;
    }
    switch (parkStep)
    {
    case ParkStep::MeetAttendant:
        parkStep = ParkStep::InspectTickets;
        Speak("놀이공원 안내원", "손님들이 검은 티켓을 받고 사라졌어요. 매표소를 살펴봐 주세요.");
        break;
    case ParkStep::InspectTickets:
        StartParkFight(false);
        break;
    case ParkStep::InspectCarousel:
        StartParkFight(true);
        break;
    case ParkStep::ClaimCore:
        Award(Rpg::CloudParkCoreExperience, 150);
        ++encounter.progress.crystals;
        ++encounter.progress.skillPoints;
        parkStep = ParkStep::ReportAttendant;
        Say("회전목마의 마력 코어 획득 · 경험치 +220 · 골드 +150 · 스킬 포인트 +1");
        break;
    case ParkStep::ReportAttendant:
        Award(Rpg::CloudParkReportExperience, 100);
        encounter.progress.potions = (std::min)(99, encounter.progress.potions + 2);
        parkStep = ParkStep::Complete;
        Speak("놀이공원 안내원", "손님들이 돌아왔어요! 경험치 +160 · 골드 +100 · 체력 물약 +2");
        break;
    default:
        break;
    }
}

inline void EnterArena(bool boss)
{
    arenaBossPending = boss;
    arenaEntryPending = true;
    arenaFadeTime = arenaFadeDuration;
    moving = false;
    keys.fill(false);
}

inline bool CanInteractWithObjective()
{
    if (questStep == QuestStep::InspectFountain)
    {
        return Distance(player, {18.f, 18.f}) < 3.3f ||
               Distance(player, ObjectivePosition()) < 2.5f;
    }
    return Distance(player, ObjectivePosition()) < 2.5f;
}

inline void Interact()
{
    if (CanInteractWithObjective())
    {
        switch (questStep)
        {
        case QuestStep::MeetResearcher:
            questStep = QuestStep::InspectMarket;
            Speak("연구원 보름", "시장에서 별빛이 사라졌어. 검은 흔적을 먼저 살펴봐 줘.");
            return;
        case QuestStep::InspectMarket:
            questStep = QuestStep::InspectFountain;
            Say("시장 진열대에 차가운 검은 가루가 남아 있어요. 광장 분수로 이어집니다.");
            return;
        case QuestStep::InspectFountain:
            EnterArena(false);
            return;
        case QuestStep::ReportResearcher:
            Award(100, 80);
            encounter.progress.potions = (std::min)(99, encounter.progress.potions + 1);
            questStep = QuestStep::InspectTelescope;
            Say("6장 완료 · 경험치 +100 · 골드 +80 · 체력 물약 +1. 관측소를 조사하세요.");
            return;
        case QuestStep::InspectTelescope:
            EnterArena(true);
            return;
        case QuestStep::ClaimCore:
            Award(140, 150);
            ++encounter.progress.crystals;
            ++encounter.progress.skillPoints;
            starMagicUnlocked = true;
            questStep = QuestStep::ActivateGate;
            player = camera = arenaReturn;
            Say("7장 보상 · 경험치 +140 · 골드 +150 · 마력 코어 · 스킬 포인트 +1. "
                "별빛 장치 활성화가 기본 해금되었습니다!");
            return;
        case QuestStep::ActivateGate:
            gateOpened = true;
            questStep = QuestStep::ExploreArchive;
            Say("별빛 마법이 봉인 장치에 닿자 기록 구역의 문이 열렸습니다.");
            return;
        case QuestStep::ExploreArchive:
            Award(120, 0);
            encounter.progress.manaPotions =
                (std::min)(99, encounter.progress.manaPotions + 2);
            questStep = QuestStep::Complete;
            Say("봉인 기록: 악몽은 지구 곳곳의 별빛 장치를 노립니다. "
                "경험치 +120 · 마나 물약 +2");
            return;
        default:
            break;
        }
    }
    if (InArena())
    {
        return;
    }
    for (const auto& resident : residents)
    {
        if (Distance(player, {resident.x, resident.y}) < 2.3f)
        {
            Speak(resident.name, resident.line);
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
    if (height < 40.f)
    {
        return;
    }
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

inline bool ParkProp(Transform p, int kind)
{
    const size_t frame = kind == 2 || kind == 3
                             ? static_cast<size_t>(clockTime * (kind == 2 ? 3.f : 5.f)) % 16
                             : 0;
    const auto& mesh = models->GetParkProp(kind, kind == 0 ? 0.f : 1.f,
                                         kind == 0 ? 1.f : 0.f, frame);
    if (mesh.empty())
    {
        return false;
    }
    const Point screen = Project(p);
    graphics->DrawModel(mesh, screen.x, screen.y, p.scale * Scale(), p.scale * Scale());
    return true;
}

inline bool Walkable(Point p)
{
    if (interior == Interior::AmusementPark)
    {
        if (p.x < 1 || p.x > 31 || p.y < 1 || p.y > 30)
        {
            return false;
        }
        return Distance(p, {9, 10}) > 3.f && Distance(p, {23, 10}) > 2.3f &&
               Distance(p, {8, 20}) > 1.8f && Distance(p, {24, 20}) > 1.8f;
    }
    else if (interior != Interior::Outside)
    {
        return p.x >= 1 && p.x <= 15 && p.y >= 2 && p.y <= 15 &&
               !(p.x > 6 && p.x < 10 && p.y < 5);
    }
    if (p.x < 1 || p.x > 33.6f || p.y < 1 || p.y > 33)
    {
        return false;
    }
    if (InArena())
    {
        return true;
    }
    if (!gateOpened && p.x > 29.6f && p.x < 32.2f && p.y > 11.3f && p.y < 12.4f)
    {
        return false;
    }
    if ((p.x > 16.4f && p.x < 19.6f && p.y > 16.4f && p.y < 19.6f) ||
        (p.x > 28.2f && p.x < 29.5f && p.y > 12.2f && p.y < 13.5f) ||
        (p.x > 30.7f && p.x < 32.3f && p.y > 7.7f && p.y < 9.3f))
    {
        return false;
    }
    for (size_t i = 0; i < buildings.size(); ++i)
    {
        const auto& building = buildings[i];
        if (i == observatoryIndex)
        {
            if (p.x > building.x - .3f && p.x < building.x + building.width + .3f &&
                p.y > building.y - .3f && p.y < building.y + building.depth + .3f)
            {
                return false;
            }
            continue;
        }
        const auto& bounds = BuildingVisuals::Get(buildingStyles[i]);
        const float centerX = building.x + building.width * .5f;
        const float centerY = building.y + building.depth * .5f;
        if (std::abs(p.x - centerX) < bounds.halfWidth * buildingScales[i] + .35f &&
            std::abs(p.y - centerY) < bounds.halfDepth * buildingScales[i] + .35f)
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
    interior = Interior::Outside;
    shopOpen = false;
    models = &visualModels;
    for (size_t i = 0; i < buildings.size(); ++i)
    {
        if (!buildingMeshes[i].empty())
        {
            continue;
        }
        const auto& building = buildings[i];
        const auto& bounds = BuildingVisuals::Get(buildingStyles[i]);
        buildingScales[i] = (std::min)(building.width / (bounds.halfWidth * 2.f),
                                       building.depth / (bounds.halfDepth * 2.f));
        buildingMeshes[i] = models->Get(static_cast<ModelId>(
            int(ModelId::VillageHouseLilac) + buildingStyles[i]));
        for (auto& vertex : buildingMeshes[i])
        {
            vertex.r *= .65f + .35f * building.roof.r;
            vertex.g *= .65f + .35f * building.roof.g;
            vertex.b *= .65f + .35f * building.roof.b;
        }
    }
    player = camera = {8, 32};
    facing = {-.7071f, -.7071f};
    paused = false;
    exitRequested = false;
    huntingRequested = false;
    arenaFadeTime = 0;
    arenaEntryPending = false;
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
            if (ParkFighting())
            {
                interior = Interior::AmusementPark;
                player = camera = {16, 26};
                StartParkFight(parkStep == ParkStep::FightCarousel);
            }
            else
            {
                StartFight(questStep == QuestStep::FightBoss);
            }
        }
    }
    if (questStep == QuestStep::ClaimCore)
    {
        player = camera = {18, 26};
        Say("격리 구역에 남은 마력 코어를 회수하세요.");
    }
    else if (!InArena())
    {
        Say("구름 마을에 도착했습니다.");
    }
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

inline bool EnterBuilding()
{
    constexpr std::array<int, 3> indices{0, 1, 3};
    constexpr std::array<Interior, 3> rooms{Interior::Station, Interior::Market, Interior::Clinic};
    for (size_t i = 0; i < indices.size(); ++i)
    {
        const auto& building = buildings[indices[i]];
        const Point door{building.x + building.width * .5f, building.y + building.depth + 1.f};
        if (Distance(player, door) < 2.5f)
        {
            interiorReturn = door;
            interior = rooms[i];
            player = camera = {8, 12};
            keys.fill(false);
            moving = false;
            messageTime = 0;
            return true;
        }
    }
    return false;
}

inline void Key(unsigned char key, bool down)
{
    if (arenaFadeTime > 0)
    {
        return;
    }
    const bool pressed = down && !keys[key];
    keys[key] = down;
    if (!pressed)
    {
        return;
    }
    if (shopOpen)
    {
        if (key == 'e' || key == 27)
        {
            shopOpen = false;
            keys.fill(false);
        }
        else if (key == '1' || key == '2')
        {
            const int price = key == '1' ? 20 : 25;
            int& count = key == '1' ? encounter.progress.potions : encounter.progress.manaPotions;
            if (count >= 99)
            {
                Say("물약을 더 보관할 수 없습니다.");
            }
            else if (encounter.progress.coins < price)
            {
                Say("골드가 부족합니다.");
            }
            else
            {
                encounter.progress.coins -= price;
                ++count;
                Say(key == '1' ? "체력 물약을 구매했습니다." : "마나 물약을 구매했습니다.");
            }
        }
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
    if (key == CombatKeys::Transform)
    {
        if (Fighting())
        {
            Say("전투 중에는 변신을 해제할 수 없습니다.");
        }
        else
        {
            PlayerForm::Toggle();
            Say(PlayerForm::Transformed() ? "별빛 마법소녀로 변신했습니다."
                                           : "변신을 해제했습니다. [T]로 다시 변신할 수 있습니다.");
        }
        return;
    }
    if (combat.Dead())
    {
        if (key == CombatKeys::Retry && Fighting())
        {
            combat.health = float(encounter.progress.stats.maxHealth);
            combat.mana = float(encounter.progress.stats.maxMana);
            if (ParkFighting())
            {
                player = camera = {16, 26};
                StartParkFight(parkStep == ParkStep::FightCarousel);
            }
            else
            {
                StartFight(questStep == QuestStep::FightBoss);
            }
        }
        else if (key == CombatKeys::ReturnToTown)
        {
            if (ParkFighting())
            {
                interior = Interior::Outside;
                player = camera = interiorReturn;
                combat.health = float(encounter.progress.stats.maxHealth);
                combat.mana = float(encounter.progress.stats.maxMana);
                combat.enemies.clear();
                parkStep = parkStep == ParkStep::FightCarousel
                               ? ParkStep::InspectCarousel : ParkStep::InspectTickets;
                Say("놀이공원에서 돌아왔습니다. 물약을 준비한 뒤 다시 도전하세요.");
            }
            else
            {
                exitRequested = true;
            }
        }
        return;
    }
    if (!speaker.empty())
    {
        if (key == 'e')
        {
            speaker.clear();
            messageTime = 0;
        }
        return;
    }
    if (key == 'e')
    {
        if (interior == Interior::AmusementPark)
        {
            if (!ParkFighting() && Distance(player, parkExit) < 2.5f)
            {
                interior = Interior::Outside;
                player = camera = interiorReturn;
                keys.fill(false);
                Say("구름 마을로 돌아왔습니다.");
            }
            else
            {
                InteractPark();
            }
            return;
        }
        if (interior != Interior::Outside)
        {
            if (Distance(player, interiorExit) < 1.6f)
            {
                interior = Interior::Outside;
                player = camera = interiorReturn;
                keys.fill(false);
            }
            else if (Distance(player, serviceDesk) < 2.3f)
            {
                if (interior == Interior::Station)
                {
                    exitRequested = true;
                }
                else if (interior == Interior::Market)
                {
                    shopOpen = true;
                    moving = false;
                    keys.fill(false);
                }
                else
                {
                    combat.health = float(encounter.progress.stats.maxHealth);
                    combat.mana = float(encounter.progress.stats.maxMana);
                    Speak("간호사 미르", "체력과 마나를 모두 회복했어요.");
                }
            }
            return;
        }
        if (!InArena() && EnterBuilding())
        {
            return;
        }
        if (!InArena() && Distance(player, huntingEntrance) < 2.5f)
        {
            huntingRequested = true;
            return;
        }
        if (!InArena() && questStep == QuestStep::Complete &&
            Distance(player, parkEntrance) < 2.5f)
        {
            interiorReturn = parkEntrance;
            interior = Interior::AmusementPark;
            player = camera = {16, 26};
            keys.fill(false);
            Say("구름 놀이공원에 들어왔습니다.");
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
    if (paused || !speaker.empty() || shopOpen)
    {
        return;
    }
    Performance::Scope scope("cpu.new_town.update_ms");
    if (arenaFadeTime > 0)
    {
        arenaFadeTime = (std::max)(0.f, arenaFadeTime - dt);
        if (arenaFadeTime == 0 && arenaEntryPending)
        {
            StartFight(arenaBossPending);
            arenaEntryPending = false;
            arenaFadeTime = arenaFadeDuration;
        }
        return;
    }
    clockTime += dt;
    PlayerForm::UpdateEffect(dt);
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
        const float speed = GameInput::MovementSpeed() * dt;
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
        std::array<Point, fountainKinds.size()> previousPositions{};
        const size_t count = (std::min)(combat.enemies.size(), previousPositions.size());
        for (size_t i = 0; i < count; ++i)
        {
            previousPositions[i] = combat.enemies[i].position;
        }
        combat.Update(dt, player, encounter, Walkable);
        for (size_t i = 0; i < count; ++i)
        {
            const float traveled = Distance(combat.enemies[i].position, previousPositions[i]);
            enemyMoving[i] = traveled > .001f;
            enemyTravel[i] += traveled;
        }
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
            combat.shots.clear();
            combat.hostileShots.clear();
            combat.poisonZones.clear();
            combat.damageNumbers.clear();
            combat.cast = combat.burst = combat.starfall = 0.f;
            if (parkStep == ParkStep::FightCarousel)
            {
                parkCore = combat.enemies.front().position;
                parkStep = ParkStep::ClaimCore;
                Say("회전목마가 멈췄습니다. 남겨진 마력 코어를 회수하세요.");
            }
            else if (parkStep == ParkStep::FightVisitors)
            {
                parkStep = ParkStep::InspectCarousel;
                Award(Rpg::CloudParkVisitorsExperience, 0);
                Say("놀이공원의 악몽을 물리쳤습니다. 경험치 +160 · 중앙 회전목마를 조사하세요.");
            }
            else if (questStep == QuestStep::FightBoss)
            {
                corePosition = combat.enemies.front().position;
                questStep = QuestStep::ClaimCore;
                Say("관측소의 악몽을 물리쳤습니다. 남겨진 마력 코어를 회수하세요.");
            }
            else
            {
                questStep = QuestStep::ReportResearcher;
                player = camera = arenaReturn;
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

inline void DrawFountain(const Transform& p)
{
    Cuboid(p, 2.f, 2.f, 6.f, {.79f, .83f, .84f}, {.55f, .63f, .68f});
    Ground({p.x, p.y, 7}, 2.f, 2.f, {.24f, .65f, .76f});
    Cuboid({p.x + .85f, p.y + .85f, 7}, .3f, .3f, 18.f,
           {.82f, .86f, .91f}, {.61f, .69f, .76f});
    for (int i = 0; i < 4; ++i)
    {
        const float offset = .2f * float(i);
        const float height = 26.f + 6.f * std::sin(clockTime * 4.f + float(i));
        const Point peak = Project({p.x + 1.f, p.y + 1.f, height});
        const Point a = Project({p.x + .3f + offset, p.y + .4f, 8});
        const Point b{a.x + 2.f * Scale(), a.y};
        graphics->Triangle(peak.x, peak.y, a.x, a.y, b.x, b.y, .68f, .94f, 1.f, .7f);
    }
}

inline void Draw()
{
    Performance::Scope scope("cpu.new_town.draw_ms");
    scene.BeginSync();
    if (interior == Interior::AmusementPark)
    {
        scene.Place("park/ground", {}, RenderLayer::Background,
                    [](const Actor&, const Transform& p)
                    {
                        Ground(p, 32, 32, {.68f, .83f, .76f});
                        Ground({13, 2}, 6, 27, {.91f, .78f, .81f});
                        Ground({5, 15}, 22, 5, {.91f, .78f, .81f});
                        Ground({13.5f, 2}, 1, 27, {.98f, .89f, .67f});
                        Ground({17.5f, 2}, 1, 27, {.98f, .89f, .67f});
                    });
        scene.Place("park/ferris_wheel", {9, 10}, RenderLayer::World,
                    [](const Actor&, const Transform& p)
                    {
                        if (ParkProp(p, 2))
                        {
                            return;
                        }
                        Cuboid({p.x - 2.5f, p.y - 2.5f}, 5, 5, 5.f,
                               {.69f, .77f, .89f}, {.55f, .62f, .75f});
                        const Point center = Project({p.x, p.y, 108.f});
                        for (int i = 0; i < 12; ++i)
                        {
                            const float angle = float(i) * .523599f + clockTime * .13f;
                            const Point rim{center.x + std::cos(angle) * 64.f * Scale(),
                                            center.y + std::sin(angle) * 64.f * Scale()};
                            graphics->Triangle(center.x, center.y, rim.x, rim.y,
                                               rim.x + 2.f * Scale(), rim.y,
                                               .93f, .62f, .76f, 1.f);
                            if (i % 2 == 0)
                            {
                                graphics->Effect(rim.x - 7.f * Scale(), rim.y - 7.f * Scale(),
                                                 14.f * Scale(), 14.f * Scale(), clockTime, 2);
                            }
                        }
                    });
        scene.Place("park/tea_cups", {23, 10}, RenderLayer::World,
                    [](const Actor&, const Transform& p)
                    {
                        if (ParkProp(p, 3))
                        {
                            return;
                        }
                        Cuboid({p.x - 2, p.y - 2}, 4, 4, 7.f,
                               {.79f, .65f, .86f}, {.60f, .52f, .77f});
                        for (int i = 0; i < 3; ++i)
                        {
                            const float angle = clockTime * .7f + float(i) * 2.0944f;
                            Cuboid({p.x + std::cos(angle), p.y + std::sin(angle), 8.f},
                                   .75f, .75f, 13.f, {.98f, .84f, .91f},
                                   {.84f, .56f, .75f});
                        }
                    });
        for (int i = 0; i < 2; ++i)
        {
            const float x = i == 0 ? 8.f : 24.f;
            scene.Place("park/stall/" + std::to_string(i), {x, 20}, RenderLayer::World,
                        [i](const Actor&, const Transform& p)
                        {
                            if (i == 1 && ParkProp(p, 4))
                            {
                                return;
                            }
                            Cuboid(p, 2.2f, 1.7f, 37.f,
                                   {.98f, .75f, .84f}, {.79f, .62f, .78f});
                            Cuboid({p.x + .35f, p.y + 1.72f, 16.f}, 1.5f, .08f,
                                   15.f, {.66f, .82f, .87f}, {.49f, .67f, .78f});
                            Cuboid({p.x - .2f, p.y - .2f, 37.f}, 2.6f, 2.1f,
                                   5.f, {.99f, .83f, .88f}, {.87f, .67f, .79f});
                        });
        }
        for (int i = 0; i < 4; ++i)
        {
            const float x = i % 2 == 0 ? 11.f : 20.f;
            const float y = i < 2 ? 14.f : 25.f;
            scene.Place("park/bench/" + std::to_string(i), {x, y}, RenderLayer::World,
                        [](const Actor&, const Transform& p)
                        {
                            ParkProp(p, 5);
                        });
        }
        for (int i = 0; i < 4; ++i)
        {
            const float x = i % 2 == 0 ? 14.f : 23.f;
            const float y = i < 2 ? 14.f : 25.f;
            scene.Place("park/lamp/" + std::to_string(i), {x, y}, RenderLayer::World,
                        [](const Actor&, const Transform& p)
                        {
                            ParkProp(p, 6);
                        });
        }
        scene.Place("park/exit", {parkExit.x, parkExit.y, 24}, RenderLayer::Objective,
                    [](const Actor&, const Transform& p)
                    {
                        const Point s = Project(p);
                        graphics->Nameplate(s.x, s.y,
                                            Distance(player, parkExit) < 2.5f
                                                ? "[E] 구름 마을로" : "출구",
                                            17 * Scale(), 1, .87f, .57f, true);
                    });
        scene.Place("park/attendant", {parkAttendant.x, parkAttendant.y},
                    RenderLayer::World, [](const Actor&, const Transform& p)
                    {
                        Model(p, ModelId::StoreClerk, {0, 1});
                    });
        if (parkStep != ParkStep::FightCarousel && parkStep != ParkStep::ClaimCore &&
            parkStep != ParkStep::Complete)
        {
            scene.Place("park/carousel/dormant", {parkCarousel.x, parkCarousel.y},
                        RenderLayer::World, [](const Actor&, const Transform& p)
                        {
                            const auto& mesh = models->GetParkMonster(0, 0, 1, 0);
                            if (!mesh.empty())
                            {
                                const Point s = Project(p);
                                graphics->DrawModel(mesh, s.x, s.y, Scale(), Scale());
                            }
                        });
        }
        if (!ParkFighting() && parkStep != ParkStep::Complete)
        {
            const Point target = ParkObjectivePosition();
            scene.Place("park/quest/target", {target.x, target.y, 80},
                        RenderLayer::Objective, [target](const Actor&, const Transform& p)
                        {
                            const Point s = Project(p);
                            graphics->Nameplate(s.x, s.y,
                                                Distance(player, target) < 2.5f
                                                    ? "[E] 목표" : "목표",
                                                17 * Scale(), 1, .87f, .57f, true);
                        });
        }
        if (parkStep == ParkStep::ClaimCore)
        {
            scene.Place("park/quest/core", {parkCore.x, parkCore.y, 12},
                        RenderLayer::World, [](const Actor&, const Transform& p)
                        {
                            Model(p, ModelId::Crystal, {1, 0});
                        });
        }
    }
    else if (interior != Interior::Outside)
    {
        scene.Place("interior/room", {}, RenderLayer::Background,
                    [](const Actor&, const Transform& p)
                    {
                        const bool station = interior == Interior::Station;
                        Ground(p, 16, 16, station ? Color{.44f, .50f, .62f}
                                                   : Color{.87f, .80f, .68f});
                        Cuboid({0, 0}, 16, .4f, 72.f, {.83f, .86f, .92f},
                               {.68f, .73f, .82f});
                        if (station)
                        {
                            Ground({0, 0.5f, 1}, 16, 1.1f, {.11f, .12f, .20f});
                            Ground({0, .7f, 2}, 16, .12f, {.62f, .66f, .76f});
                            Ground({0, 1.3f, 2}, 16, .12f, {.62f, .66f, .76f});
                            Ground({0, 1.65f, 2}, 16, .3f, {.86f, .72f, .40f});
                            Ground({2, 10, 1}, 12, 1.4f, {.39f, .42f, .52f});
                        }
                        Ground({7.5f, 13.5f, 1}, 1.f, 1.f, {.94f, .77f, .36f});
                    });
        // Sort by the front edge so the counter covers the staff's lower body.
        scene.Place("interior/desk", {8.f, 5.35f}, RenderLayer::World,
                    [](const Actor&, const Transform& p)
                    {
                        const bool clinic = interior == Interior::Clinic;
                        Cuboid({p.x - 1.8f, p.y - 1.15f, p.z}, 3.6f, 1.15f, 43.f,
                               clinic ? Color{.81f, .88f, .86f} : Color{.70f, .54f, .43f},
                               clinic ? Color{.64f, .76f, .76f} : Color{.53f, .41f, .35f});
                    });
        scene.Place("interior/staff", {8, 3}, RenderLayer::World,
                    [](const Actor&, const Transform& p)
                    {
                        const int index = interior == Interior::Station ? 0
                                          : interior == Interior::Market ? 1 : 4;
                        Model(p, residents[index].model, {0, 1});
                    });
        if (interior == Interior::Station)
        {
            for (const float x : {3.f, 12.f})
            {
                scene.Place("interior/bench/" + std::to_string(int(x)), {x, 8},
                            RenderLayer::World, [](const Actor&, const Transform& p)
                            {
                                Model(p, ModelId::Bench, {1, 0});
                            });
                scene.Place("interior/column/" + std::to_string(int(x)), {x, 1.9f},
                            RenderLayer::World, [](const Actor&, const Transform& p)
                            {
                                Cuboid(p, .45f, .45f, 64.f, {.76f, .79f, .86f},
                                       {.62f, .65f, .73f});
                            });
            }
            scene.Place("interior/platform_sign", {6, .6f, 49}, RenderLayer::World,
                        [](const Actor&, const Transform& p)
                        {
                            Cuboid(p, 3.5f, .25f, 15.f, {.25f, .37f, .52f},
                                   {.17f, .26f, .40f});
                        });
        }
        else if (interior == Interior::Market)
        {
            for (int i = 0; i < 4; ++i)
            {
                const float x = i < 2 ? 2.2f : 11.7f;
                const float y = i % 2 == 0 ? 5.8f : 9.2f;
                scene.Place("interior/market/shelf/" + std::to_string(i), {x, y},
                            RenderLayer::World, [](const Actor&, const Transform& p)
                            {
                                Cuboid(p, 2.2f, .65f, 30.f, {.74f, .56f, .42f},
                                       {.56f, .40f, .32f});
                                for (int item = 0; item < 3; ++item)
                                {
                                    const Color color = item == 0 ? Color{.94f, .45f, .51f}
                                                      : item == 1 ? Color{.52f, .73f, .90f}
                                                                  : Color{.94f, .78f, .43f};
                                    Cuboid({p.x + .25f + item * .58f, p.y + .17f, 31.f},
                                           .33f, .28f, 10.f, color, color);
                                }
                            });
            }
        }
        else if (interior == Interior::Clinic)
        {
            for (const float x : {2.5f, 13.f})
            {
                scene.Place("interior/bed/" + std::to_string(int(x)), {x, 6.f},
                            RenderLayer::World, [](const Actor&, const Transform& p)
                            {
                                Model(p, ModelId::InteriorMedicalBedView0, {1, 0});
                            });
            }
        }
        scene.Place("interior/service", {serviceDesk.x, serviceDesk.y, 56}, RenderLayer::Objective,
                    [](const Actor&, const Transform& p)
                    {
                        if (Distance(player, serviceDesk) < 2.3f)
                        {
                            const Point s = Project(p);
                            const char* label = interior == Interior::Station ? "[E] 별빛역행 탑승"
                                                : interior == Interior::Market ? "[E] 물약 구매"
                                                                               : "[E] 회복";
                            graphics->Nameplate(s.x, s.y, label, 16 * Scale());
                        }
                    });
        scene.Place("interior/exit", {interiorExit.x, interiorExit.y, 26}, RenderLayer::Objective,
                    [](const Actor&, const Transform& p)
                    {
                        const Point s = Project(p);
                        graphics->Nameplate(s.x, s.y, "[E] 마을로", 16 * Scale());
                    });
    }
    else if (InArena())
    {
        scene.Place("arena/ground", {}, RenderLayer::Background,
                    [](const Actor&, const Transform& p)
                    {
                        Ground(p, 34, 34, {.30f, .32f, .44f});
                        Ground({2, 2}, 30, 30, {.39f, .42f, .55f});
                        Ground({6, 6}, 22, 22, {.55f, .53f, .64f});
                        Ground({8, 8}, 18, 18, {.44f, .45f, .58f});
                    });
        for (int i = 0; i < 5; ++i)
        {
            const float y = 4.f + 6.f * float(i);
            for (const float x : {.5f, 33.5f})
            {
                scene.Place("arena/tree/" + std::to_string(i) + "/" + std::to_string(int(x)),
                            {x, y}, RenderLayer::World,
                            [](const Actor&, const Transform& p)
                            {
                                Model(p, ModelId::TreeB, {1, 0});
                            });
            }
        }
    }
    else
    {
        scene.Place("ground", {}, RenderLayer::Background, [](const Actor&, const Transform& p)
                    {
                        Ground(p, 34, 34, {.64f, .79f, .69f});
                        Ground({12, 12}, 11, 11, {.91f, .83f, .66f});
                        Ground({7, 0}, 2.5f, 34, {.76f, .73f, .66f});
                        Ground({0, 15}, 34, 2.5f, {.76f, .73f, .66f});
                        Ground({15, 12}, 2.5f, 22, {.76f, .73f, .66f});
                });
    if (questStep == QuestStep::Complete)
    {
        scene.Place("park/entrance", {parkEntrance.x, parkEntrance.y}, RenderLayer::World,
                    [](const Actor&, const Transform& p)
                    {
                        if (ParkProp(p, 0))
                        {
                            return;
                        }
                        Cuboid({p.x - 1.6f, p.y - .3f}, .35f, .35f, 72.f,
                               {.96f, .77f, .83f}, {.74f, .59f, .75f});
                        Cuboid({p.x + 1.25f, p.y - .3f}, .35f, .35f, 72.f,
                               {.96f, .77f, .83f}, {.74f, .59f, .75f});
                        Cuboid({p.x - 1.6f, p.y - .3f, 64}, 3.2f, .35f, 15.f,
                               {.98f, .83f, .62f}, {.85f, .59f, .76f});
                    });
        scene.Place("park/entrance/label", {parkEntrance.x, parkEntrance.y, 90},
                    RenderLayer::Objective, [](const Actor&, const Transform& p)
                    {
                        const Point s = Project(p);
                        graphics->Nameplate(s.x, s.y,
                                            Distance(player, parkEntrance) < 2.5f
                                                ? "[E] 구름 놀이공원" : "구름 놀이공원",
                                            17 * Scale(), 1, .87f, .57f, true);
                    });
    }
    scene.Place("hunting/entrance", {huntingEntrance.x, huntingEntrance.y, 2},
                RenderLayer::Objective, [](const Actor&, const Transform& p)
                {
                    const Point s = Project(p);
                    const bool nearby = Distance(player, huntingEntrance) < 2.5f;
                    Ground({p.x - .575f, p.y - .575f, p.z}, 1.15f, 1.15f,
                           nearby ? Color{1.f, .83f, .43f}
                                  : Color{.74f, .61f, .82f});
                    graphics->Nameplate(s.x, s.y - 25 * Scale(),
                                        nearby ? "[E] 구름 숲 사냥터" : "구름 숲 사냥터",
                                        16 * Scale(), 1, .85f, .56f, true);
                });
    scene.Place("plaza/fountain", {17, 17}, RenderLayer::World,
                [](const Actor&, const Transform& p)
                {
                    DrawFountain(p);
                });
    for (int i = 0; i < 4; ++i)
    {
        const float x = i < 2 ? 15.4f : 20.2f;
        const float y = i % 2 == 0 ? 17.f : 20.2f;
        scene.Place("plaza/planter/" + std::to_string(i), {x, y}, RenderLayer::World,
                    [](const Actor&, const Transform& p)
                    {
                        Cuboid(p, .45f, .45f, 6.f, {.42f, .66f, .50f}, {.70f, .65f, .58f});
                        Ground({p.x + .1f, p.y + .15f, 7}, .25f, .2f, {.95f, .66f, .77f});
                    });
    }
    scene.Place("archive/path", {30, 9.5f}, RenderLayer::Background,
                [](const Actor&, const Transform& p)
                {
                    Ground(p, 1.8f, 5.5f, {.76f, .73f, .66f});
                });
    scene.Place("archive/gate", {30, 11.7f}, RenderLayer::World,
                [](const Actor&, const Transform& p)
                {
                    if (!gateOpened)
                    {
                        Cuboid(p, 1.8f, .3f, 38.f, {.24f, .29f, .48f},
                               {.35f, .43f, .57f});
                    }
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
        const Point seat = i < 2 ? Point{12.f, 17.f + i * 4.f}
                                   : Point{21.f, 18.f + (i - 2) * 3.f};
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
        scene.Place("building/" + std::to_string(i),
                    {building.x + building.width * .5f, building.y + building.depth * .5f},
                    RenderLayer::World, [i](const Actor&, const Transform& p)
                    {
                        const Point s = Project(p);
                        if (i == observatoryIndex)
                        {
                            const auto& observatory = buildings[i];
                            Cuboid({observatory.x, observatory.y}, observatory.width,
                                   observatory.depth, 74.f, observatory.roof, observatory.wall);
                            return;
                        }
                        const float scale = buildingScales[i] * Scale();
                        graphics->DrawModel(buildingMeshes[i], s.x, s.y, scale, scale);
                    });
        scene.Place("building/label/" + std::to_string(i),
                    {building.x + building.width * .5f,
                     building.y + building.depth * .5f,
                     i == observatoryIndex ? 90.f :
                         BuildingVisuals::Get(buildingStyles[i]).labelHeight * buildingScales[i]},
                    RenderLayer::Overlay, [building, i](const Actor&, const Transform& p)
                    {
                        const float distance = Distance(
                            player, {building.x + building.width * .5f,
                                     building.y + building.depth + 1.f});
                        if (distance > 5.f)
                        {
                            return;
                        }
                        const Point s = Project(p);
                        const bool hasInterior = i == 0 || i == 1 || i == 3;
                        const std::string label = std::string(building.name) +
                                                  (hasInterior && distance < 2.5f ? " [E]" : "");
                        graphics->Nameplate(s.x, s.y, label, 15 * Scale());
                    });
    }
    for (int i = 0; i < 12; ++i)
    {
        const float x = i % 2 ? 29.f : 3.f;
        const float y = 3.f + i * 2.5f;
        if (!Walkable({x, y}) || Distance({x, y}, huntingEntrance) < 3.f ||
            std::any_of(residents.begin(), residents.end(), [x, y](const Resident& resident)
                        {
                            return Distance({x, y}, {resident.x, resident.y}) < 2.f;
                        }))
        {
            continue;
        }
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
                        if (Distance(player, {resident.x, resident.y}) > 3.5f)
                        {
                            return;
                        }
                        const Point s = Project(p);
                        graphics->Nameplate(s.x, s.y, resident.name, 14 * Scale());
                    });
    }
    }
    const Point look = combat.cast > 0 ? combat.castDirection : facing;
    auto& hero = scene.Place("hero", {player.x, player.y}, RenderLayer::World,
                [look](const Actor&, const Transform& p)
                {
                    const ModelId frame = PlayerForm::Transformed()
                                              ? static_cast<ModelId>(CharacterVisual::FrameIndex(
                                                    combat.cast, moving, walkFrame))
                                              : static_cast<ModelId>(int(ModelId::StudentIdle) +
                                                    (moving ? 1 + int(walkFrame) % 4 : 0));
                    Model(p, frame, look);
                });
    for (const auto& shot : combat.shots)
    {
        auto pose = CharacterVisual::FacingSpellPose(shot.position.x, shot.position.y, shot.age,
                                                     shot.wandFacing.x, shot.wandFacing.y, 40);
        pose.z += shot.launchHeight * (1.f - (std::min)(1.f, shot.age / .18f));
        scene.Place("spell/" + std::to_string(shot.id), pose, RenderLayer::World,
                    [](const Actor&, const Transform& p)
                    {
                        const Point s = Project(p);
                        const float size = CharacterVisual::SpellSize * Scale();
                        graphics->Effect(s.x - size / 2, s.y - size / 2, size, size, clockTime, 2);
                    });
    }
    CombatEffects::Spells(scene, *graphics, combat, Scale(), Project);
    CombatEffects::DamagePopups(scene, *graphics, combat.damageNumbers, Scale(), Project);
    CombatEffects::Recovery(scene, *graphics, hero, combat.actions, 0.f, Scale(), Project);
    CombatEffects::Transformation(scene, *graphics, hero, 0.f, Scale(), Project);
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
            constexpr std::array<int, 4> parkAssets{1, 2, 3, 1};
            const bool parkEnemy = ParkFighting();
            const int asset = enemy.boss ? 0
                                       : parkEnemy ? parkAssets[i] : fountainAssets[i];
            size_t frame = enemyMoving[i] ? 2 + size_t(enemyTravel[i] * 4.f) % 4
                                          : size_t(clockTime * 2.f) % 2;
            if (!enemy.boss && enemy.attackMotion > MonsterAnimation::ImpactRemaining)
            {
                const auto skill = MonsterSkills::Get(enemy.kind);
                scene.Place("enemy/skill/" + std::to_string(i),
                            {enemy.position.x, enemy.position.y, 74}, RenderLayer::Objective,
                            [skill](const Actor&, const Transform& p)
                            {
                                const Point s = Project(p);
                                graphics->Nameplate(s.x, s.y, skill.warning, 13 * Scale(),
                                                    1.f, .67f, .47f);
                            });
            }
            if (enemy.boss && enemy.phase == 1)
            {
                const float windup = (std::max)(0.f, (std::min)(1.f, 1.f - enemy.timer / .85f));
                frame = 6 + size_t(windup * 2.f);
            }
            else if (enemy.boss && enemy.phase == 2)
            {
                frame = 9;
            }
            else if (enemy.boss && enemy.phase == 3)
            {
                const float age = (std::max)(0.f, enemy.BossRecovery() - enemy.timer);
                if (age < .36f)
                {
                    frame = 9 + (std::min)(size_t(2), size_t(age / .12f));
                }
            }
            else if (!enemy.boss && enemy.attackMotion > 0)
            {
                const float age = MonsterAnimation::Duration - enemy.attackMotion;
                frame = 6 + (std::min)(size_t(5), size_t((std::max)(0.f, age) * 7.5f));
            }
            scene.Place("enemy/" + std::to_string(i),
                        {enemy.position.x, enemy.position.y, 0, enemy.boss ? 1.3f : 1.f},
                        RenderLayer::World, [enemy, asset, frame, parkEnemy](const Actor&,
                                                                            const Transform& p)
                        {
                            const auto& mesh = parkEnemy
                                ? models->GetParkMonster(asset, frame, enemy.facing.x,
                                                         enemy.facing.y)
                                : models->GetCloudMonster(asset, frame, enemy.facing.x,
                                                          enemy.facing.y);
                            if (!mesh.empty())
                            {
                                const Point s = Project(p);
                                const float scale = p.scale * Scale();
                                graphics->DrawModel(mesh, s.x, s.y, scale, scale);
                            }
                            else
                            {
                                const ModelId fallback = enemy.boss ? ModelId::ShadowEater
                                    : MonsterAnimation::FacingModel(enemy.kind, clockTime,
                                        enemy.attackMotion, enemy.facing.x, enemy.facing.y);
                                Model(p, fallback, enemy.facing);
                            }
                        });
            if (enemy.carouselBoss)
            {
                const bool exposed = enemy.phase == 3;
                scene.Place("enemy/carousel/guard", {enemy.position.x, enemy.position.y, 2},
                            RenderLayer::Shadow, [exposed](const Actor&, const Transform& p)
                            {
                                Ground({p.x - 1.55f, p.y - 1.55f, p.z}, 3.1f, 3.1f,
                                       exposed ? Color{1.f, .77f, .33f, .42f}
                                               : Color{.39f, .63f, 1.f, .42f});
                            });
                scene.Place("enemy/carousel/state", {enemy.position.x, enemy.position.y, 110},
                            RenderLayer::Objective, [exposed](const Actor&, const Transform& p)
                            {
                                const Point s = Project(p);
                                graphics->Nameplate(s.x, s.y,
                                                    exposed ? "방어 해제 · 반격 기회"
                                                            : "별빛 방어 · 피해 감소",
                                                    14 * Scale(),
                                                    exposed ? 1.f : .68f,
                                                    exposed ? .82f : .83f,
                                                    exposed ? .48f : 1.f);
                            });
            }
            if (enemy.boss && enemy.phase == 1)
            {
                const Point warning = enemy.pattern == 0 ? enemy.position : enemy.aim;
                scene.Place("enemy/warning", {warning.x, warning.y, 2},
                            RenderLayer::Shadow, [](const Actor&, const Transform& p)
                            {
                                Ground({p.x - 1.25f, p.y - 1.25f, p.z}, 2.5f, 2.5f,
                                       {1.f, .19f, .29f, .85f});
                                Ground({p.x - 1.1f, p.y - 1.1f, p.z + .1f}, 2.2f, 2.2f,
                                       {.74f, .15f, .28f, .7f});
                            });
            }
        }
    }
    if (interior == Interior::Outside && !Fighting() && questStep != QuestStep::Complete)
    {
        const Point target = ObjectivePosition();
        const bool inRange = CanInteractWithObjective();
        if (questStep == QuestStep::InspectFountain)
        {
            scene.Place("quest/ground_marker", {target.x, target.y, 2.f}, RenderLayer::World,
                        [](const Actor&, const Transform& p)
                        {
                            Ground({p.x - .55f, p.y - .55f, p.z}, 1.1f, 1.1f,
                                   {.40f, .28f, .18f});
                            Ground({p.x - .43f, p.y - .43f, p.z + .1f}, .86f, .86f,
                                   {1.f, .80f, .25f});
                        });
        }
        const char* targetName = nullptr;
        float nameHeight = 52.f;
        switch (questStep)
        {
        case QuestStep::MeetResearcher:
        case QuestStep::ReportResearcher:
            nameHeight = 64.f;
            break;
        case QuestStep::InspectMarket: targetName = "시장의 검은 흔적"; break;
        case QuestStep::InspectFountain: targetName = "광장 분수"; break;
        case QuestStep::InspectTelescope: targetName = "별빛 망원경"; break;
        case QuestStep::ClaimCore: targetName = "마력 코어"; break;
        case QuestStep::ActivateGate: targetName = "봉인 장치"; break;
        case QuestStep::ExploreArchive: targetName = "기록 구역"; break;
        default: break;
        }
        scene.Place("quest/target", {target.x, target.y, nameHeight}, RenderLayer::Objective,
                    [inRange, targetName](const Actor&, const Transform& p)
                    {
                        const Point s = Project(p);
                        if (inRange && targetName)
                        {
                            graphics->Nameplate(s.x, s.y, targetName, 14 * Scale());
                        }
                        graphics->Nameplate(s.x, s.y - 26.f * Scale(),
                                            inRange ? "[E] 목표" : "목표", 16 * Scale(),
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
    scene.EndSync();
    graphics->BeginWorld();
    scene.Render(RenderLayer::Background, RenderLayer::Overlay);
    graphics->EndWorld(clockTime);
    scene.Render(RenderLayer::Objective, RenderLayer::UserInterface);
    Quad(Screen(20, 20), Screen(750, 20), Screen(750, 138), Screen(20, 138),
         {.055f, .058f, .10f, .94f});
    Quad(Screen(20, 20), Screen(24, 20), Screen(24, 138), Screen(20, 138),
         {1.f, .76f, .39f});
    const Point title = Screen(38, 49);
    graphics->Text(title.x, title.y,
                   interior == Interior::AmusementPark
                       ? "8장 · 멈춘 놀이공원의 비밀" : QuestTitle(),
                   23 * Scale(),
                   1.f, .76f, .39f);
    const Point objective = Screen(38, 81);
    graphics->Text(objective.x, objective.y,
                   interior == Interior::AmusementPark ? ParkObjective() : Objective(),
                   18 * Scale(),
                   1.f, .76f, .39f);
    const Point status = Screen(38, 114);
    const std::string statusLine = "레벨 " + std::to_string(encounter.progress.stats.level) +
                                   " · 경험치 " +
                                   std::to_string(encounter.progress.ExperienceInLevel()) +
                                   " · 골드 " + std::to_string(encounter.progress.coins) +
                                   " · 스킬 포인트 " +
                                   std::to_string(encounter.progress.skillPoints);
    graphics->Text(status.x, status.y, statusLine, 16 * Scale(), .90f, .92f, .96f);
    if ((questStep == QuestStep::FightBoss || parkStep == ParkStep::FightCarousel) &&
        !combat.enemies.empty())
    {
        const auto& boss = combat.enemies.front();
        const float ratio = (std::max)(0.f, boss.health / boss.enhancedBossMaxHealth);
        Quad(Screen(450, 155), Screen(830, 155), Screen(830, 168), Screen(450, 168),
             {.15f, .14f, .22f});
        Quad(Screen(450, 155), Screen(450 + 380 * ratio, 155),
             Screen(450 + 380 * ratio, 168), Screen(450, 168), {.93f, .36f, .58f});
        const Point bossLabel = Screen(505, 147);
        graphics->Text(bossLabel.x, bossLabel.y,
                       parkStep == ParkStep::FightCarousel
                           ? "악몽의 회전목마" : "관측소의 악몽", 16 * Scale(),
                       1, .82f, .86f);
    }
    CombatVitals::Draw(*graphics, screenWidth, screenHeight, combat.health, combat.mana,
                       encounter.progress);
    if (shopOpen)
    {
        Quad(Screen(340, 270), Screen(940, 270), Screen(940, 510), Screen(340, 510),
             {.055f, .058f, .10f, .94f});
        const Point health = Screen(370, 326);
        const Point mana = Screen(370, 376);
        const Point close = Screen(370, 466);
        graphics->Text(health.x, health.y, "[1] 체력 물약 · 20골드", 21 * Scale(), 1, .9f, .8f);
        graphics->Text(mana.x, mana.y, "[2] 마나 물약 · 25골드", 21 * Scale(), 1, .9f, .8f);
        graphics->Text(close.x, close.y, "[E / ESC] 닫기", 16 * Scale(), .9f, .92f, .96f);
    }
    if (!speaker.empty() || messageTime > 0)
    {
        const bool dialogue = !speaker.empty();
        const float top = dialogue ? 607.f : 680.f;
        const float bottom = dialogue ? 735.f : 738.f;
        Quad(Screen(190, top), Screen(1090, top), Screen(1090, bottom),
             Screen(190, bottom), {.055f, .058f, .10f, .94f});
        if (dialogue)
        {
            const Point name = Screen(215, 640);
            graphics->Text(name.x, name.y, speaker, 21 * Scale(), 1, .81f, .90f);
            const Point hint = Screen(215, 718);
            graphics->Text(hint.x, hint.y, "[E] 계속", 15 * Scale(), .90f, .92f, .96f);
        }
        const Point note = Screen(215, dialogue ? 680.f : 715.f);
        graphics->Text(note.x, note.y, message, 17 * Scale(), 1, .95f, .83f);
    }
    if (combat.Dead())
    {
        const Point note = Screen(390, 420);
        graphics->Text(note.x, note.y,
                       ParkFighting()
                           ? "쓰러졌습니다 · [E] 다시 도전 · [M] 구름 마을로"
                           : "쓰러졌습니다 · [E] 다시 도전 · [M] 별빛역으로",
                       20 * Scale(),
                       1, .79f, .83f);
    }
    if (arenaFadeTime > 0)
    {
        const float remaining = arenaFadeTime / arenaFadeDuration;
        const float opacity = arenaEntryPending ? 1.f - remaining : remaining;
        const float width = float(screenWidth);
        const float height = float(screenHeight);
        Quad({0, 0}, {width, 0}, {width, height}, {0, height}, {0, 0, 0, opacity});
    }
    Quad(Screen(20, 748), Screen(1260, 748), Screen(1260, 782), Screen(20, 782),
         {.055f, .058f, .10f, .94f});
    const Point controls = Screen(36, 772);
    graphics->Text(controls.x, controls.y,
                   "WASD 이동 · Shift 달리기 · Space 점프 · J 공격 · K/L 스킬 · "
                   "U/I 물약 · E 상호작용 · T 변신 · F 루미",
                   17 * Scale(), 1.f, .76f, .39f);
    graphics->Flush();
}

inline bool ConsumeExit()
{
    const bool result = exitRequested;
    exitRequested = false;
    return result;
}

inline bool ConsumeHuntingRequest()
{
    const bool requested = huntingRequested;
    huntingRequested = false;
    return requested;
}

inline void ReturnFromHunting()
{
    interior = Interior::Outside;
    player = camera = {huntingEntrance.x - 1.5f, huntingEntrance.y + .5f};
    keys.fill(false);
    Say("구름 숲 사냥터에서 돌아왔습니다.");
    scene.Clear();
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
    parkStep = ParkStep::MeetAttendant;
    questStarted = false;
    speaker.clear();
    questStep = stage >= 2 ? QuestStep::Complete
                : stage == 1 ? QuestStep::InspectTelescope
                             : QuestStep::MeetResearcher;
    starMagicUnlocked = stage >= 2;
    gateOpened = stage >= 2;
    combat = MainQuest::Combat{};
    scene.Clear();
}

inline void SetParkMonitorStep(int stage)
{
    parkStep = stage >= 2 ? ParkStep::Complete
               : stage == 1 ? ParkStep::InspectCarousel : ParkStep::MeetAttendant;
    player = camera = stage >= 2 ? Point{parkEntrance.x + 1.5f,
                                         parkEntrance.y + 1.5f}
                                 : Point{16, 26};
    interior = stage >= 2 ? Interior::Outside : Interior::AmusementPark;
    interiorReturn = parkEntrance;
    combat.health = float(encounter.progress.stats.maxHealth);
    combat.mana = float(encounter.progress.stats.maxMana);
    combat.enemies.clear();
    keys.fill(false);
    speaker.clear();
    messageTime = 0;
    scene.Clear();
    if (stage >= 2)
    {
        Say("놀이공원 사건 완료 · 구름 마을에서 다음 탐험을 시작하세요.");
    }
}

inline const char* MonitorObjective()
{
    return interior == Interior::AmusementPark ? ParkObjective() : Objective();
}

inline WorldMonitor::Scene MonitorSnapshot(bool questComplete, bool ticketOwned)
{
    WorldMonitor::Scene snapshot;
    snapshot.id = "new_town";
    snapshot.name = "구름 마을";
    snapshot.paused = paused;
    snapshot.objective = !questComplete ? "5장 별빛역 사건 완료 후 개방"
                         : !ticketOwned ? "별빛역 승차권 발매기에서 100골드 티켓 구매"
                                        : MonitorObjective();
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
    WorldMonitor::Town park;
    park.id = "cloud_amusement_park";
    park.name = "구름 놀이공원";
    park.population = parkStep == ParkStep::Complete ? 6 : 1;
    park.atmosphere = ParkFighting() ? "악몽 몬스터와 전투 중"
                      : parkStep == ParkStep::Complete ? "운행 재개 · 손님 복귀"
                                                       : "운행 중단 · 손님 실종 조사 중";
    park.disposition = "안내원이 손님들의 안전을 걱정하고 있습니다.";
    park.rumors = {"검은 티켓을 받은 손님이 사라졌습니다.",
                   "회전목마에서 악몽의 기척이 느껴집니다."};
    snapshot.towns.push_back(park);
    snapshot.npcs.push_back({"park_attendant", "놀이공원 안내원",
                             interior == Interior::AmusementPark ? "대화 가능" : "입구 근무 중",
                             parkAttendant.x, parkAttendant.y, 0, true});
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
