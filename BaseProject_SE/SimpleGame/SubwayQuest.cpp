#include "stdafx.h"
#include "SubwayQuest.h"

#include "MagicalTheme.h"

#include "CharacterVisual.h"
#include "CombatVitals.h"
#include "CombatEffects.h"
#include "CombatKeys.h"
#include "CompanionFollow.h"
#include "GameInput.h"
#include "MonsterAnimation.h"
#include "PrimitiveModels.h"
#include "QuestCombat.h"
#include "SceneGraph.h"

namespace SubwayQuest
{
namespace
{
using Game::Actor;
using Game::RenderLayer;
using Game::Transform;
using Hunting::ModelId;
using MainQuest::Distance;
using MainQuest::Point;

enum class Step
{
    MeetStaff,
    InspectBlackout,
    ClearShadows,
    BoardTrain,
    FightConductor,
    TakeFragment,
    MeetReina,
    Return
};

struct Color
{
    float r, g, b, a = 1.f;
};

constexpr Point Exit{14, 28}, Staff{10, 25}, Train{14, 7}, Conductor{14, 8};
constexpr std::array<Point, 3> Breakers{{{7, 19}, {22, 17}, {8, 12}}};
constexpr Point Reina{20, 22};
constexpr float InteractRange = 2.f;
constexpr Color Gold{.96f, .85f, .52f};
constexpr Color Pink{.99f, .50f, .71f};
constexpr Color Ink{.08f, .07f, .14f, .94f};
constexpr std::array<Point, 8> Columns{{
    {3, 5}, {25, 5}, {3, 12}, {25, 12}, {3, 20}, {25, 20}, {3, 27}, {25, 27}}};

Renderer* graphics = nullptr;
const Hunting::PrimitiveModels* models = nullptr;
Game::SceneGraph scene;
MainQuest::State encounter;
MainQuest::Combat combat;
Step step = Step::MeetStaff;
Point player = Exit, camera = Exit, facing{-.70710678f, -.70710678f};
std::array<bool, 256> keys{};
bool paused = false, exitRequested = false, summoned = false, moving = false;
bool travelEnabled = false, ticketOwned = false, travelRequested = false;
enum class StationMenu
{
    Closed,
    Reception,
    Destinations
};

StationMenu stationMenu = StationMenu::Closed;
float clockTime = 0, walkFrame = 0, messageTime = 0;
float lightningClock = 0, lightningWarning = 0, lightningFlash = 0;
Point lightningTarget{}, lightningSecond{};
std::array<bool, 3> inspected{};
int clueCount = 0;
std::string message;
int screenWidth = 1280, screenHeight = 800;

bool Fighting()
{
    return step == Step::ClearShadows || step == Step::FightConductor;
}

void Say(const std::string& line)
{
    message = line;
    messageTime = 5.f;
}

float Scale()
{
    return (std::min)(screenWidth / 1280.f, screenHeight / 800.f);
}

Point Screen(float x, float y)
{
    return {(screenWidth - 1280 * Scale()) * .5f + x * Scale(),
            (screenHeight - 800 * Scale()) * .5f + y * Scale()};
}

Point Project(Transform p)
{
    const float x = p.x - camera.x, y = p.y - camera.y;
    return Screen(640 + (x - y) * 40, 430 + (x + y) * 20 - p.z);
}

void Triangle(Point a, Point b, Point c, Color color)
{
    graphics->Triangle(a.x, a.y, b.x, b.y, c.x, c.y, color.r, color.g, color.b, color.a);
}

void Quad(Point a, Point b, Point c, Point d, Color color)
{
    Triangle(a, b, c, color);
    Triangle(a, c, d, color);
}

void Panel(float x, float y, float w, float h, Color color)
{
    Quad(Screen(x, y), Screen(x + w, y), Screen(x + w, y + h), Screen(x, y + h), color);
}

void Text(float x, float y, const std::string& text, float size, Color color)
{
    const Point p = Screen(x, y);
    graphics->Text(p.x, p.y, text, size * Scale(), color.r, color.g, color.b, color.a);
}

void Ground(Transform p, float w, float h, Color color)
{
    Quad(Project(p), Project({p.x + w, p.y, p.z}), Project({p.x + w, p.y + h, p.z}),
         Project({p.x, p.y + h, p.z}), color);
}

void Cuboid(Transform p, float width, float depth, float height, Color top, Color side)
{
    const Transform raised{p.x, p.y, p.z + height};
    Quad(Project({p.x, p.y + depth, p.z}),
         Project({p.x + width, p.y + depth, p.z}),
         Project({p.x + width, p.y + depth, raised.z}),
         Project({p.x, p.y + depth, raised.z}), side);
    Quad(Project({p.x + width, p.y, p.z}),
         Project({p.x + width, p.y + depth, p.z}),
         Project({p.x + width, p.y + depth, raised.z}),
         Project({p.x + width, p.y, raised.z}), side);
    Ground(raised, width, depth, top);
}

void Disc(Transform p, float radius, Color color)
{
    const Point center = Project(p);
    for (int i = 0; i < 24; ++i)
    {
        const float a = i * .26179939f, b = (i + 1) * .26179939f;
        Triangle(center, Project({p.x + radius * std::cos(a), p.y + radius * std::sin(a), p.z}),
                 Project({p.x + radius * std::cos(b), p.y + radius * std::sin(b), p.z}), color);
    }
}

void Model(Transform p, ModelId id, Point look)
{
    const Point screen = Project(p);
    graphics->DrawModel(models->GetFacing(id, look.x, look.y), screen.x, screen.y,
                        p.scale * Scale(), p.scale * Scale());
}

void Label(const std::string& id, Transform p, const char* text, bool objective = false,
           Actor* parent = nullptr)
{
    scene.Place(id, p, objective ? RenderLayer::Objective : RenderLayer::Overlay,
                [text, objective](const Actor&, const Transform& world)
                {
                    Point s = Project(world);
                    if (objective)
                    {
                        const Point low = Screen(135, 170), high = Screen(1145, 670);
                        s.x = (std::max)(low.x, (std::min)(high.x, s.x));
                        s.y = (std::max)(low.y, (std::min)(high.y, s.y));
                    }
                    graphics->Nameplate(s.x, s.y, text, 16 * Scale(), 1.f, .95f, .86f, objective);
                },
                parent);
}

bool Walkable(Point p)
{
    if (p.x < 1.f || p.x > 29.f || p.y < 1.f || p.y > 29.f)
    {
        return false;
    }
    for (Point column : Columns)
    {
        if (Distance(p, column) < .75f)
        {
            return false;
        }
    }
    return true;
}

void BuildScene()
{
    Performance::Scope scope("cpu.subway.static_scene_build_ms");
    scene.Clear();
    auto& root = scene.Place("subway", {}, RenderLayer::Ground);
    scene.Place("subway/floor", {}, RenderLayer::Background,
                [](const Actor&, const Transform& p)
                {
                    Ground(p, 30.f, 30.f, {.23f, .25f, .34f});
                },
                &root);
    scene.Place("subway/platform", {4.f, 5.f, 1.f}, RenderLayer::Background,
                [](const Actor&, const Transform& p)
                {
                    Ground(p, 22.f, 23.f, {.48f, .48f, .59f});
                    Ground({p.x, p.y, 2.f}, 22.f, .8f, {.86f, .72f, .40f});
                    Ground({p.x + 3.f, p.y + 18.f, 2.f}, 16.f, 2.f,
                           {.37f, .39f, .51f});
                },
                &root);
    scene.Place("subway/rails", {4.f, 2.f, 1.f}, RenderLayer::Background,
                [](const Actor&, const Transform& p)
                {
                    Ground(p, 22.f, 2.6f, {.11f, .12f, .20f});
                    Ground({p.x, p.y + .5f, p.z + 1.f}, 22.f, .14f, {.62f, .66f, .76f});
                    Ground({p.x, p.y + 1.9f, p.z + 1.f}, 22.f, .14f, {.62f, .66f, .76f});
                },
                &root);
    scene.Place("subway/last_train", {8.f, 2.f, 2.f}, RenderLayer::World,
                [](const Actor&, const Transform& p)
                {
                    Cuboid(p, 14.f, 2.f, 42.f, {.25f, .33f, .48f}, {.37f, .47f, .65f});
                    for (int i = 0; i < 5; ++i)
                    {
                        Ground({p.x + .6f + i * 2.6f, p.y + 1.8f, p.z + 20.f},
                               1.5f, .18f, {.66f, .81f, .89f});
                    }
                },
                &root);
    for (size_t i = 0; i < Columns.size(); ++i)
    {
        const Point p = Columns[i];
        scene.Place("subway/column/" + std::to_string(i), {p.x, p.y, 2.f}, RenderLayer::World,
                    [](const Actor&, const Transform& world)
                    {
                        Cuboid(world, .8f, .8f, 68.f, {.69f, .70f, .79f}, {.39f, .42f, .53f});
                    },
                    &root);
    }
    for (int i = 0; i < 4; ++i)
    {
        const Point p{i % 2 == 0 ? 7.f : 22.f, i < 2 ? 10.f : 21.f};
        scene.Place("subway/bench/" + std::to_string(i), {p.x, p.y, 2.f, .9f},
                    RenderLayer::World,
                    [](const Actor&, const Transform& world)
                    {
                        Model(world, ModelId::Bench, {1, 0});
                    },
                    &root);
    }
    for (int i = 0; i < 3; ++i)
    {
        const Point p = Breakers[i];
        scene.Place("subway/breaker/" + std::to_string(i), {p.x, p.y, 2.f},
                    RenderLayer::World,
                    [](const Actor&, const Transform& world)
                    {
                        Cuboid(world, .7f, .45f, 40.f, {.65f, .71f, .80f},
                               {.30f, .38f, .49f});
                        const Point s = Project({world.x + .35f, world.y + .48f, world.z + 28.f});
                        const float size = 5.f * Scale();
                        Quad({s.x - size, s.y - size}, {s.x + size, s.y - size},
                             {s.x + size, s.y + size}, {s.x - size, s.y + size},
                             {.93f, .48f, .37f});
                    },
                    &root);
    }
    scene.Place("subway/ticket_gate", {10.f, 24.f, 2.f}, RenderLayer::World,
                [](const Actor&, const Transform& p)
                {
                    Cuboid(p, 1.3f, 1.8f, 20.f, {.58f, .71f, .80f}, {.31f, .39f, .51f});
                    Cuboid({p.x + 7.f, p.y, p.z}, 1.3f, 1.8f, 20.f,
                           {.58f, .71f, .80f}, {.31f, .39f, .51f});
                },
                &root);
    Label("subway/sign", {14.f, 12.f, 72.f}, "별빛역 · 마지막 열차", false, &root);
    scene.RetainSubtree(root);
}

void StartFight(bool boss)
{
    PlayerForm::Transformed() = true;
    encounter.active = true;
    encounter.step = boss ? MainQuest::Step::Boss : MainQuest::Step::Shadows;
    const float health = combat.health, mana = combat.mana;
    combat.Enter(encounter);
    combat.health = health;
    combat.mana = mana;
    if (boss)
    {
        auto& bossEnemy = combat.enemies.front();
        bossEnemy.position = Conductor;
        bossEnemy.enhancedBossMaxHealth = 300.f +
                                          (encounter.progress.stats.level - 1) * 26.f;
        bossEnemy.health = bossEnemy.enhancedBossMaxHealth;
        bossEnemy.timer = .6f;
        lightningClock = 2.4f;
        lightningWarning = 0.f;
        lightningFlash = 0.f;
        summoned = false;
        step = Step::FightConductor;
    }
    else
    {
        for (size_t i = 0; i < combat.enemies.size(); ++i)
        {
            auto& enemy = combat.enemies[i];
            enemy.position = {10.f + i * 4.f, 14.f + float(i % 2) * 3.f};
            enemy.kind = i == 0 ? 1 : i == 1 ? 5 : 8;
            enemy.health = 36.f + encounter.progress.stats.level * 8.f;
            enemy.timer = .5f + i * .35f;
        }
        step = Step::ClearShadows;
    }
}

void RetryFight()
{
    encounter.progress.EnsureStorySupplies();
    combat.health = float(encounter.progress.stats.maxHealth);
    combat.mana = float(encounter.progress.stats.maxMana);
    const bool boss = step == Step::FightConductor;
    player = camera = boss ? Point{14, 14} : Point{14, 20};
    StartFight(boss);
    paused = false;
    keys.fill(false);
}

const char* Objective()
{
    switch (step)
    {
    case Step::MeetStaff:
        return "별빛역 역무원에게 마지막 열차에 대해 물어보세요.";
    case Step::InspectBlackout:
        return "정전 구역의 배전반 세 곳을 조사하세요.";
    case Step::ClearShadows:
        return "정전 구역의 유령 마법사·박쥐·도깨비를 처치하세요.";
    case Step::BoardTrain:
        return "승강장 끝 마지막 열차를 조사하세요.";
    case Step::FightConductor:
        return "검은 차장을 처치하세요. 번개 표식과 돌진을 피하세요.";
    case Step::TakeFragment:
        return "열차 앞의 큰 검은 조각을 회수하세요.";
    case Step::MeetReina:
        return "승강장에 나타난 레이나와 대화하세요.";
    case Step::Return:
        return travelEnabled ? "역무원에게 [E]로 대화 · 구름역 티켓 구매 / 탑승"
                             : "별빛역 출구로 돌아가 미아에게 알리세요.";
    }
    return "";
}

void Interact()
{
    if (combat.actions.height > 0)
    {
        return;
    }
    if (step == Step::Return && travelEnabled && Distance(player, Staff) < InteractRange)
    {
        stationMenu = StationMenu::Reception;
        moving = false;
        keys.fill(false);
        return;
    }
    if (step == Step::Return && Distance(player, Exit) < InteractRange)
    {
        exitRequested = true;
        return;
    }
    if (step == Step::MeetStaff && Distance(player, Staff) < InteractRange)
    {
        step = Step::InspectBlackout;
        Say("역무원: 마지막 열차가 멈춘 뒤 배전반 세 곳이 동시에 꺼졌어요. 이상한 승객도 봤고요.");
    }
    else if (step == Step::InspectBlackout)
    {
        for (size_t i = 0; i < Breakers.size(); ++i)
        {
            if (inspected[i] || Distance(player, Breakers[i]) >= InteractRange)
            {
                continue;
            }
            inspected[i] = true;
            ++clueCount;
            if (clueCount == int(Breakers.size()))
            {
                StartFight(false);
                Say("루미: 세 배전반에 같은 검은 손자국이 있어! 승강장 쪽에서 악몽이 몰려와!");
            }
            else
            {
                Say("배전반에 검은 조각의 전류가 남아 있습니다. 조사 " +
                    std::to_string(clueCount) + "/3");
            }
            return;
        }
    }
    else if (step == Step::BoardTrain && Distance(player, Train) < InteractRange)
    {
        StartFight(true);
        Say("검은 차장: 마지막 열차에 탑승하실 승객은… 도망칠 수 없습니다.");
    }
    else if (step == Step::TakeFragment && Distance(player, Train) < InteractRange)
    {
        const auto previous = encounter.progress.stats;
        encounter.progress.Award(Rpg::SubwayQuestExperience);
        combat.health += encounter.progress.stats.maxHealth - previous.maxHealth;
        combat.mana += encounter.progress.stats.maxMana - previous.maxMana;
        encounter.progress.coins = (std::min)(1000000, encounter.progress.coins + 250);
        ++encounter.progress.crystals;
        step = Step::MeetReina;
        Say("큰 검은 조각과 마력 핵을 회수했어요! 경험치 +" +
            std::to_string(Rpg::SubwayQuestExperience) + " · 골드 +250");
    }
    else if (step == Step::MeetReina && Distance(player, Reina) < InteractRange)
    {
        step = Step::Return;
        Say("레이나: 이 열차는 시작일 뿐이야. 조각을 지켜. 다음 정거장에서 다시 만나자.");
    }
}

void DrawBreaker(Transform p)
{
    const float pulse = .4f + .2f * std::sin(clockTime * 6.f);
    Disc(p, .28f, {.93f, .51f, .31f, pulse});
}

void DrawTarget(const std::string& id, Point target, float height, const char* title,
                const char* prompt)
{
    const bool ready = Distance(player, target) < InteractRange && combat.actions.height <= 0;
    scene.Place(id + "/ground", {target.x, target.y, 2}, RenderLayer::Shadow,
                [ready](const Actor&, const Transform& p)
                {
                    const Color color = ready ? Gold : Color{.91f, .72f, .35f, .8f};
                    Quad(Project({p.x - .35f, p.y - .35f, p.z}),
                         Project({p.x + .35f, p.y - .35f, p.z}),
                         Project({p.x + .35f, p.y + .35f, p.z}),
                         Project({p.x - .35f, p.y + .35f, p.z}), color);
                });
    Label(id + "/name", {target.x, target.y, height}, ready ? prompt : title, true);
}

void DrawHud()
{
    Panel(20, 20, 730, 118, {.055f, .058f, .10f, .94f});
    Panel(20, 20, 4, 118, {1.f, .76f, .39f});
    Text(38, 49, "5장 · 마지막 열차", 23, {1.f, .76f, .39f});
    Text(38, 81, Objective(), 18, {1.f, .76f, .39f});
    Text(38, 114,
         "레벨 " + std::to_string(encounter.progress.stats.level) + " · 경험치 " +
             std::to_string(encounter.progress.ExperienceInLevel()) + " · 골드 " +
             std::to_string(encounter.progress.coins) + " · 조사 " +
             std::to_string(clueCount) + "/3",
         16, {.90f, .92f, .96f});
    CombatVitals::Draw(*graphics, screenWidth, screenHeight, combat.health, combat.mana,
                       encounter.progress);
    if (step == Step::FightConductor)
    {
        const auto& boss = combat.enemies.front();
        Panel(370, 151, 540, 40, Ink);
        Text(390, 175, boss.Enraged() ? "검은 차장 · 과부하" : "검은 차장", 16, Pink);
        const float ratio = (std::max)(0.f, boss.health / boss.enhancedBossMaxHealth);
        Panel(535, 166, 350 * ratio, 9, Pink);
    }
    if (messageTime > 0)
    {
        Panel(155, 680, 970, 62, {.055f, .058f, .10f, .94f});
        Text(180, 718, message, 19, {1.f, .76f, .39f});
    }
    if (paused || combat.Dead())
    {
        Panel(355, 316, 570, 170, Ink);
        Text(385, 363, combat.Dead() ? "쓰러졌습니다" : "별빛역 · 일시정지", 26, Pink);
        Text(385, 411, combat.Dead() ? "[E] 다시 도전" : "[ESC] 계속", 18, Gold);
        if (combat.Dead())
        {
            Text(385, 449, "[M] 마을로 돌아가기 · 물약 정비", 18, Gold);
        }
    }
    Panel(20, 748, 1240, 34, {.055f, .058f, .10f, .94f});
    Text(36, 772,
         "WASD 이동 · Shift 달리기 · Space 점프 · J 공격 · K/L 스킬 · "
         "U/I 물약 · E 상호작용 · T 변신 · F 루미",
         17, {1.f, .76f, .39f});
}
void DrawStationMenu()
{
    if (stationMenu == StationMenu::Closed)
    {
        return;
    }
    Panel(350, 240, 580, 300, {.055f, .058f, .10f, .94f});
    Text(385, 285, "별빛역 · 역무원", 23, {1.f, .76f, .39f});
    if (stationMenu == StationMenu::Reception)
    {
        Text(385, 345, "[1] 티켓 구매", 22, Gold);
        Text(385, 395, "[2] 역 나가기", 22, Gold);
        Text(385, 495, "[ESC] 대화 닫기", 18, Gold);
    }
    else
    {
        Text(385, 335, ticketOwned ? "[1] 구름역 · 티켓 보유 · 탑승"
                                   : "[1] 구름역 · 100골드", 22, Gold);
        Text(385, 385, "[2] ???", 22, Gold);
        Text(385, 435, "[3] ???", 22, Gold);
        Text(385, 495, "[ESC] 이전 메뉴", 18, Gold);
    }
}
} // namespace

void Open(Renderer& renderer, const Hunting::PrimitiveModels& assets, const Rpg::Progress& progress)
{
    const auto previous = encounter.progress.stats;
    encounter.progress = progress;
    encounter.progress.Recalculate();
    if (graphics && !combat.Dead())
    {
        combat.health += encounter.progress.stats.maxHealth - previous.maxHealth;
        combat.mana += encounter.progress.stats.maxMana - previous.maxMana;
    }
    if (!graphics)
    {
        graphics = &renderer;
        models = &assets;
        encounter.active = true;
        combat.health = float(encounter.progress.stats.maxHealth);
        combat.mana = float(encounter.progress.stats.maxMana);
        combat.variedSkills = true;
        combat.advanceQuestOnDefeat = false;
        BuildScene();
    }
    if (step == Step::MeetStaff)
    {
        Say("루미: 별빛역의 전기가 이상해. 가까운 역무원에게 [E]로 물어보자.");
    }
    paused = false;
    exitRequested = false;
    stationMenu = StationMenu::Closed;
    keys.fill(false);
}

void Resize(int width, int height)
{
    screenWidth = width;
    screenHeight = height;
}

void Pause()
{
    stationMenu = StationMenu::Closed;
    paused = true;
    keys.fill(false);
}

void Key(unsigned char key, bool down)
{
    const bool pressed = down && !keys[key];
    keys[key] = down;
    if (!pressed)
    {
        return;
    }
    if (key == CombatKeys::Transform && !paused && !combat.Dead())
    {
        if (Fighting())
        {
            Say("전투 중에는 변신을 해제할 수 없습니다.");
        }
        else
        {
            stationMenu = StationMenu::Closed;
            PlayerForm::Toggle();
            Say(PlayerForm::Transformed() ? "별빛 마법소녀로 변신했습니다."
                                           : "변신을 해제했습니다. [T]로 다시 변신할 수 있습니다.");
        }
        return;
    }
    if (stationMenu != StationMenu::Closed)
    {
        if (key == 27)
        {
            stationMenu = stationMenu == StationMenu::Destinations
                              ? StationMenu::Reception
                              : StationMenu::Closed;
        }
        else if (stationMenu == StationMenu::Reception)
        {
            if (key == '1')
            {
                stationMenu = StationMenu::Destinations;
            }
            else if (key == '2')
            {
                stationMenu = StationMenu::Closed;
                exitRequested = true;
            }
        }
        else if (key == '1')
        {
            if (ticketOwned)
            {
                stationMenu = StationMenu::Closed;
                travelRequested = true;
            }
            else if (encounter.progress.coins >= 100)
            {
                encounter.progress.coins -= 100;
                ticketOwned = true;
                Say("구름역 티켓 구매 완료 · [1]을 누르면 탑승합니다.");
            }
            else
            {
                Say("구름역 티켓은 100골드입니다. 골드가 부족합니다.");
            }
        }
        else if (key == '2' || key == '3')
        {
            Say("아직 운행하지 않는 노선입니다.");
        }
        return;
    }
    if (key == 27)
    {
        paused = !paused;
        keys.fill(false);
        return;
    }
    if (combat.Dead())
    {
        if (key == CombatKeys::Retry && Fighting())
        {
            RetryFight();
        }
        else if (key == CombatKeys::ReturnToTown)
        {
            exitRequested = true;
            keys.fill(false);
        }
        return;
    }
    if (paused)
    {
        return;
    }
    if (key == 'e')
    {
        Interact();
    }
    else if (key == 'f')
    {
        Say(Fighting() ? "루미: 붉은 예고에서 벗어난 뒤에 반격해!"
                       : "루미: 노란 표식을 따라가 보자. 내가 옆에 있을게.");
    }
    else if (key == ' ')
    {
        combat.actions.Jump();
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
}

void Update(float dt)
{
    if (paused || combat.Dead() || stationMenu != StationMenu::Closed)
    {
        return;
    }
    Performance::Scope scope("cpu.subway.update_ms");
    clockTime += dt;
    PlayerForm::UpdateEffect(dt);
    messageTime -= dt;
    const float horizontal = float(keys['d']) - float(keys['a']);
    const float vertical = float(keys['s']) - float(keys['w']);
    const float length = std::hypot(horizontal, vertical);
    moving = false;
    if (length > 0)
    {
        const Point before = player;
        facing = {(horizontal + vertical) / (length * 1.41421356f),
                  (vertical - horizontal) / (length * 1.41421356f)};
        MainQuest::Combat::Move(player, facing, GameInput::MovementSpeed() * dt,
                                Walkable);
        moving = Distance(before, player) > .001f;
        walkFrame += dt * 9.f;
    }
    if (Fighting())
    {
        combat.Update(dt, player, encounter, Walkable);
        if (combat.Dead())
        {
            return;
        }
        if (step == Step::FightConductor)
        {
            const auto& boss = combat.enemies.front();
            lightningFlash = (std::max)(0.f, lightningFlash - dt);
            if (boss.health > 0 && lightningWarning > 0)
            {
                lightningWarning -= dt;
                if (lightningWarning <= 0)
                {
                    lightningFlash = .27f;
                    if (Distance(player, lightningTarget) < 1.25f ||
                        (boss.Enraged() && Distance(player, lightningSecond) < 1.25f))
                    {
                        combat.HitPlayer(boss.Enraged() ? 24.f : 18.f);
                    }
                }
            }
            else if (boss.health > 0)
            {
                lightningClock -= dt;
                if (lightningClock <= 0)
                {
                    lightningTarget = player;
                    lightningSecond = {player.x + (player.x < 14.f ? 2.8f : -2.8f), player.y};
                    lightningWarning = 1.1f;
                    lightningClock = boss.Enraged() ? 2.6f : 3.4f;
                }
            }
            if (boss.health > 0 && boss.Enraged() && !summoned)
            {
                summoned = true;
                for (Point p : {Point{9, 11}, Point{19, 11}})
                {
                    MainQuest::Enemy seed;
                    seed.position = p;
                    seed.kind = 5;
                    seed.health = 42.f;
                    seed.timer = .7f;
                    combat.enemies.push_back(seed);
                }
                Say("루미: 차장이 과부하됐어! 박쥐까지 불렀어. 번개 표식 밖으로 달려!");
            }
        }
        if (combat.Dead())
        {
            return;
        }
        const bool defeated = step == Step::FightConductor
                                  ? combat.enemies.front().health <= 0
                                  : std::none_of(combat.enemies.begin(), combat.enemies.end(),
                                                 [](const MainQuest::Enemy& enemy)
                                                 {
                                                     return enemy.health > 0;
                                                 });
        if (defeated)
        {
            const bool boss = step == Step::FightConductor;
            combat.enemies.clear();
            combat.shots.clear();
            combat.hostileShots.clear();
            combat.poisonZones.clear();
            combat.cast = 0;
            lightningWarning = lightningFlash = 0.f;
            step = boss ? Step::TakeFragment : Step::BoardTrain;
            Say(boss ? "루미: 차장이 사라졌어! 열차 앞에 남은 큰 조각을 회수하자."
                     : "루미: 정전이 잠잠해졌어. 마지막 열차를 조사하자.");
        }
        else if (keys[CombatKeys::Attack])
        {
            combat.Attack(player, facing, encounter, combat.actions.height, Walkable);
        }
    }
    else
    {
        combat.actions.Update(dt, combat.mana, float(encounter.progress.stats.maxMana));
        combat.burst -= dt;
        combat.starfall -= dt;
    }
    const float blend = 1.f - std::exp(-8.f * dt);
    camera.x += (player.x - camera.x) * blend;
    camera.y += (player.y - camera.y) * blend;
}

void Draw()
{
    Performance::Scope scope("cpu.subway.draw_ms");
    scene.BeginSync();
    const Point look = combat.cast > 0 ? combat.castDirection : facing;
    const ModelId hero = PlayerForm::Transformed()
                             ? static_cast<ModelId>(
                                   CharacterVisual::FrameIndex(combat.cast, moving, walkFrame))
                             : static_cast<ModelId>(int(ModelId::StudentIdle) +
                                                    (moving ? 1 + int(walkFrame) % 4 : 0));
    auto& heroActor = scene.Place("hero", {player.x, player.y, combat.actions.height}, RenderLayer::World,
                [hero, look](const Actor&, const Transform& p)
                {
                    Model(p, hero, look);
                });
    CombatEffects::Spells(scene, *graphics, combat, Scale(), Project);
    CombatEffects::DamagePopups(scene, *graphics, combat.damageNumbers, Scale(), Project);
    CombatEffects::Recovery(scene, *graphics, heroActor, combat.actions, 0.f, Scale(), Project);
    CombatEffects::Transformation(scene, *graphics, heroActor, 0.f, Scale(), Project);
    const Point lumi = CompanionFollow::RightOf(player, look);
    auto& companion = scene.Place("lumi", {lumi.x, lumi.y, 27 + 4 * std::sin(clockTime * 3)},
                                  RenderLayer::World,
                                  [look](const Actor&, const Transform& p)
                                  {
                                      Model(p, ModelId::Lumi, look);
                                  });
    Label("lumi/name", {0, 0, 57}, "루미 [F]", false, &companion);
    auto& staff = scene.Place("station/staff", {Staff.x, Staff.y, 0, .9f}, RenderLayer::World,
                              [](const Actor&, const Transform& p)
                              {
                                  Model(p, ModelId::Security_GuardView0,
                                        {player.x - p.x, player.y - p.y});
                              });
    Label("station/staff/name", {0, 0, 75}, "역무원", false, &staff);
    if (step >= Step::MeetReina)
    {
        auto& reina = scene.Place("station/reina", {Reina.x, Reina.y, 0, .9f},
                                  RenderLayer::World,
                                  [](const Actor&, const Transform& p)
                                  {
                                      Model(p, ModelId::Villager_07View0,
                                            {player.x - p.x, player.y - p.y});
                                  });
        Label("station/reina/name", {0, 0, 80}, "레이나", false, &reina);
    }
    if (step == Step::MeetStaff)
        DrawTarget("target/staff", Staff, 105, "목표 · 역무원", "역무원과 대화 [E]");
    else if (step == Step::InspectBlackout)
    {
        for (size_t i = 0; i < Breakers.size(); ++i)
        {
            if (inspected[i])
            {
                continue;
            }
            const Point p = Breakers[i];
            const std::string id = "target/breaker/" + std::to_string(i);
            scene.Place(id + "/pulse", {p.x, p.y, 2}, RenderLayer::Shadow,
                        [](const Actor&, const Transform& world)
                        {
                            DrawBreaker(world);
                        });
            DrawTarget(id, p, 64, "목표 · 배전반", "배전반 조사 [E]");
        }
    }
    else if (step == Step::BoardTrain || step == Step::TakeFragment)
        DrawTarget("target/train", Train, 90,
                   step == Step::TakeFragment ? "목표 · 큰 검은 조각" : "목표 · 마지막 열차",
                   step == Step::TakeFragment ? "조각 회수 [E]" : "열차 조사 [E]");
    else if (step == Step::MeetReina)
        DrawTarget("target/reina", Reina, 105, "목표 · 레이나", "레이나와 대화 [E]");
    else if (step == Step::Return)
    {
        DrawTarget("target/exit", Exit, 48, "별빛역 출구", "마을로 돌아가기 [E]");
        if (travelEnabled)
        {
            DrawTarget("target/ticket", Staff, 100, "구름 마을행 승차권",
                       "역무원과 대화 [E]");
        }
    }

    if (step == Step::TakeFragment)
    {
        scene.Place("subway/black_fragment", {Train.x, Train.y, 27, 1.2f},
                    RenderLayer::World,
                    [](const Actor&, const Transform& p)
                    {
                        Model(p, ModelId::BlackFragment, {1, 0});
                    });
    }

    if (step == Step::FightConductor && (lightningWarning > 0 || lightningFlash > 0))
    {
        const bool enraged = combat.enemies.front().Enraged();
        const int count = enraged ? 2 : 1;
        for (int i = 0; i < count; ++i)
        {
            const Point target = i == 0 ? lightningTarget : lightningSecond;
            scene.Place("lightning/" + std::to_string(i), {target.x, target.y, 3.f},
                        RenderLayer::Shadow,
                        [](const Actor&, const Transform& p)
                        {
                            const bool striking = lightningFlash > 0;
                            Disc(p, 1.25f,
                                 striking ? Color{.70f, .90f, 1.f, .75f}
                                          : Color{.55f, .29f, .88f, .44f});
                            Disc(p, .22f, {.90f, .88f, 1.f, .9f});
                            if (striking)
                            {
                                const Point top = Project({p.x, p.y, p.z + 105.f});
                                const Point bottom = Project(p);
                                const float half = 8.f * Scale();
                                Quad({top.x - half, top.y}, {top.x + half, top.y},
                                     {bottom.x + half, bottom.y},
                                     {bottom.x - half, bottom.y},
                                     {.70f, .86f, 1.f, .85f});
                            }
                        });
        }
    }

    for (size_t i = 0; i < combat.enemies.size(); ++i)
    {
        const auto enemy = combat.enemies[i];
        if (enemy.health <= 0)
        {
            continue;
        }
        const std::string id = "enemy/" + std::to_string(i);
        scene.Place(id, {enemy.position.x, enemy.position.y}, RenderLayer::World,
                    [enemy](const Actor&, const Transform& p)
                    {
                        if (enemy.boss)
                        {
                            const Point s = Project(p);
                            graphics->DrawModel(models->GetConductorBoss(
                                                    enemy.facing.x, enemy.facing.y,
                                                    lightningWarning > 0 || lightningFlash > 0
                                                        ? 2
                                                        : enemy.phase == 1 || enemy.phase == 2
                                                            ? 1
                                                            : 0),
                                                s.x, s.y, Scale() * 1.35f, Scale() * 1.35f);
                        }
                        else
                        {
                            const auto model = MonsterAnimation::FacingModel(
                                enemy.kind, clockTime, enemy.attackMotion,
                                enemy.facing.x, enemy.facing.y);
                            Model(p, model, enemy.facing);
                        }
                    });
        if (enemy.boss && enemy.phase == 1)
        {
            const Point center = enemy.pattern == 0 ? enemy.position : enemy.aim;
            scene.Place(id + "/warning", {center.x, center.y, 2}, RenderLayer::Shadow,
                        [enemy](const Actor&, const Transform& p)
                        {
                            const Color red{.98f, .20f, .30f, .54f};
                            if (enemy.pattern == 1 || enemy.pattern == 3)
                            {
                                const int spread = enemy.pattern == 1 ? 0 :
                                                   enemy.bossAttackEnraged ? 3 : 2;
                                const float length = enemy.pattern == 1 ? enemy.ChargeSpeed() * .5f : 9.f;
                                const float width = enemy.pattern == 1 ? 1.2f : .4f;
                                for (int ray = -spread; ray <= spread; ++ray)
                                {
                                    const Point d = MainQuest::BossFanDirection(enemy.facing, ray);
                                    const Point side{-d.y * width, d.x * width};
                                    const Point a = enemy.position;
                                    const Point b{a.x + d.x * length, a.y + d.y * length};
                                    Quad(Project({a.x + side.x, a.y + side.y, p.z}),
                                         Project({b.x + side.x, b.y + side.y, p.z}),
                                         Project({b.x - side.x, b.y - side.y, p.z}),
                                         Project({a.x - side.x, a.y - side.y, p.z}), red);
                                }
                            }
                            else
                            {
                                Disc(p, enemy.BossRadius(), red);
                            }
                        });
        }
    }
    for (const auto& poison : combat.poisonZones)
    {
        scene.Place("poison/" + std::to_string(poison.id), {poison.position.x, poison.position.y, 2},
                    RenderLayer::Shadow,
                    [poison](const Actor&, const Transform& p)
                    {
                        Disc(p, MonsterSkills::Poison::Radius,
                             poison.age < MonsterSkills::Poison::Warning
                                 ? Color{.94f, .35f, .23f, .55f}
                                 : Color{.52f, .83f, .29f, .66f});
                    });
    }
    for (const auto& shot : combat.shots)
    {
        auto p = CharacterVisual::FacingSpellPose(shot.position.x, shot.position.y, shot.age,
                                                  shot.wandFacing.x, shot.wandFacing.y, 40);
        p.z += shot.launchHeight * (1 - (std::min)(1.f, shot.age / .18f));
        scene.Place("spell/" + std::to_string(shot.id), p, RenderLayer::World,
                    [](const Actor&, const Transform& world)
                    {
                        const Point s = Project(world);
                        const float size = CharacterVisual::SpellSize * Scale();
                        graphics->Effect(s.x - size / 2, s.y - size / 2, size, size, clockTime, 2);
                    });
    }
    for (const auto& shot : combat.hostileShots)
    {
        scene.Place("thorn/" + std::to_string(shot.id), {shot.position.x, shot.position.y, 24},
                    RenderLayer::World,
                    [](const Actor&, const Transform& p)
                    {
                        const Point s = Project(p);
                        const float size = 9.f * Scale();
                        Triangle({s.x - size, s.y + size}, {s.x + size, s.y + size},
                                 {s.x, s.y - size}, Pink);
                    });
    }
    scene.Place("hud", {}, RenderLayer::UserInterface, [](const Actor&, const Transform&)
                {
                    DrawHud();
                    DrawStationMenu();
                });
    scene.EndSync();
    graphics->BeginWorld();
    scene.Render(RenderLayer::Background, RenderLayer::Overlay,
                 [](const Transform& p)
                 {
                     const Point s = Project(p);
                     const float margin = 260 * Scale();
                     return s.x >= -margin && s.x <= screenWidth + margin && s.y >= -margin &&
                            s.y <= screenHeight + margin;
                 });
    graphics->EndWorld(clockTime);
    scene.Render(RenderLayer::Objective, RenderLayer::UserInterface);
    graphics->Flush();
}

bool ConsumeExit()
{
    const bool requested = exitRequested;
    exitRequested = false;
    return requested;
}

void ConfigureTravel(bool enabled, bool owned)
{
    stationMenu = StationMenu::Closed;
    travelEnabled = enabled;
    ticketOwned = owned;
    travelRequested = false;
}

bool ConsumeTravel()
{
    const bool requested = travelRequested;
    travelRequested = false;
    return requested;
}

bool TicketOwned()
{
    return ticketOwned;
}

bool Defeated()
{
    return combat.Dead();
}

void Restock(int healthPotions, int manaPotions)
{
    encounter.progress.potions = healthPotions;
    encounter.progress.manaPotions = manaPotions;
    RetryFight();
}

void SetMonitorQuest(bool completed, const Rpg::Progress& progress)
{
    ConfigureTravel(false, false);
    encounter.progress = progress;
    encounter.active = true;
    step = completed ? Step::Return : Step::MeetStaff;
    combat = MainQuest::Combat{};
    combat.variedSkills = true;
    combat.advanceQuestOnDefeat = false;
    combat.health = float(progress.stats.maxHealth);
    combat.mana = float(progress.stats.maxMana);
    player = camera = completed ? Exit : Point{11.5f, 25.5f};
    inspected.fill(completed);
    clueCount = completed ? 3 : 0;
    lightningClock = lightningWarning = lightningFlash = 0.f;
    summoned = moving = exitRequested = false;
    paused = true;
    keys.fill(false);
}

void SyncGrowth(const Rpg::Progress& progress)
{
    const auto previous = encounter.progress.stats;
    encounter.progress.SyncGrowth(progress);
    if (!combat.Dead())
    {
        combat.health += encounter.progress.stats.maxHealth - previous.maxHealth;
        combat.mana += encounter.progress.stats.maxMana - previous.maxMana;
    }
}

void SetMonitorSupplies(const Rpg::Progress& progress)
{
    encounter.progress.coins = progress.coins;
    encounter.progress.potions = progress.potions;
    encounter.progress.manaPotions = progress.manaPotions;
}

bool Completed()
{
    return step == Step::Return;
}

const Rpg::Progress& Progress()
{
    return encounter.progress;
}

WorldMonitor::Scene MonitorSnapshot()
{
    WorldMonitor::Scene snapshot;
    snapshot.id = "subway";
    snapshot.name = "5장 · 마지막 열차";
    snapshot.objective = Objective();
    snapshot.paused = paused || combat.Dead();
    for (const auto& enemy : combat.enemies)
    {
        enemy.health > 0 ? ++snapshot.mobsAlive : ++snapshot.mobsDead;
    }
    return snapshot;
}
} // namespace SubwayQuest
