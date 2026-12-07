#include "stdafx.h"
#include "MagicalTheme.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include "Prologue.h"
#include "VillageWorld.h"
#include "PrologueStory.h"
#include "QuestCombat.h"
#include "PrimitiveModels.h"
#include "SceneGraph.h"
#include "SchoolScene.h"
#include "TownPopulation.h"
#include "Transformation.h"
#include "NatureVisuals.h"
#include "BuildingVisuals.h"
#include "GameInput.h"
#include "CompanionFollow.h"
#include "CombatEffects.h"
#include "CombatKeys.h"

namespace Prologue
{
namespace
{
using Game::Actor;
using Game::RenderLayer;
using Game::Transform;
using Hunting::ModelId;

using MainQuest::Distance;
using MainQuest::Point;
using QuestStep = MainQuest::Step;

struct Color
{
    float r, g, b, a = 1;
};

struct Obstacle
{
    float x, y, width, depth;
};

constexpr Point television = {VillageInterior::HomeTvX, VillageInterior::HomeTvY};
constexpr Point door = {VillageInterior::ExitX, VillageInterior::ExitY};
constexpr Point yuna = {19, 6};
constexpr Color ink = {.12f, .14f, .23f};
constexpr Color paper = {.96f, .94f, .91f};
constexpr Color pink = {.95f, .57f, .70f};
const std::array<Obstacle, 3> roomObstacles = {{
    {1, 1, 2, 1},
    {1, 5, 1.6f, 2},
    {5, 1, 2, 1.2f},
}};

Renderer* graphics = nullptr;
Hunting::PrimitiveModels models;
Game::SceneGraph scene;
Story story;
MainQuest::State quest;
MainQuest::Combat combat;
QuestStep enteredStep = QuestStep::Complete;
bool questDialogue = false, builtAlley = false;
bool questTwoRequested = false;
bool endingContinueRequested = false;
bool worldRequested = false;
float transformTime = 0;
float endingTime = 0, farewellTime = 0;
float lumiTalkTime = 0;

bool EndingSchool()
{
    return quest.active && quest.step == QuestStep::Complete && endingTime >= 4;
}

bool InAlleyScene()
{
    return quest.InAlley() && !EndingSchool();
}

bool LumiPresent()
{
    return EndingSchool() || (InAlleyScene() && quest.step >= QuestStep::Lumi);
}

std::array<bool, 256> keys = {};
std::array<bool, 4> cameraKeys = {};
Point player = {4, 4.5f};
Point camera = player;
Point cameraOffset = {0, 0};
int width = 1280, height = 800;
float time = 0, walkFrame = 0, jumpHeight = 0, jumpVelocity = 0;
float facing = 1;
Point facingDirection{.70710678f, -.70710678f};
bool paused = false, moving = false;
bool moved = false, ran = false, jumped = false, looked = false;
bool builtHome = true;

Point LumiPosition()
{
    const Point look = combat.cast > 0 ? combat.castDirection : facingDirection;
    return quest.step == QuestStep::Lumi ? Point{3, 7} : CompanionFollow::RightOf(player, look);
}

float LumiHeight()
{
    return 25 + std::sin(time * 3) * 5;
}

bool RunHeld()
{
    return GameInput::SprintHeld();
}

float Scale()
{
    return (std::min)(width / 1280.f, height / 800.f);
}

Point Project(Transform p)
{
    const float dx = p.x - camera.x, dy = p.y - camera.y;
    return {width * .5f + (dx - dy) * 40 * Scale(),
            height * .52f + ((dx + dy) * 20 - p.z) * Scale()};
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
    if (color.r < .25f && color.g < .25f && color.b < .30f && color.a > .9f &&
        w > 100 && h > 30 && h < 800)
    {
        const float scale = Scale();
        const float left = (width - 1280 * scale) * .5f + x * scale;
        const float top = (height - 800 * scale) * .5f + y * scale;
        MagicalTheme::Panel(*graphics, left, top, w * scale, h * scale, scale);
        return;
    }

    const float s = Scale();
    const float ox = (width - 1280 * s) * .5f, oy = (height - 800 * s) * .5f;
    Quad({ox + x * s, oy + y * s}, {ox + (x + w) * s, oy + y * s},
         {ox + (x + w) * s, oy + (y + h) * s}, {ox + x * s, oy + (y + h) * s}, color);
}

void Text(float x, float y, const std::string& value, float size = 20, Color color = paper)
{
    color = {MagicalTheme::TextR, MagicalTheme::TextG, MagicalTheme::TextB, color.a};

    const float s = Scale();
    graphics->Text((width - 1280 * s) * .5f + x * s, (height - 800 * s) * .5f + y * s, value,
                   size * s, color.r, color.g, color.b, color.a);
}

void Floor(Transform p, float w, float d, Color color)
{
    Quad(Project(p), Project({p.x + w, p.y, p.z}), Project({p.x + w, p.y + d, p.z}),
         Project({p.x, p.y + d, p.z}), color);
}

void DialogueText(float x, float y, const std::string& value)
{
    // UTF-8 codepoint boundaries; Korean glyphs occupy approximately twice an ASCII column.
    std::string line;
    int columns = 0;
    for (size_t i = 0; i < value.size();)
    {
        const unsigned char lead = static_cast<unsigned char>(value[i]);
        const size_t bytes = lead < 0x80 ? 1 : lead < 0xE0 ? 2 : lead < 0xF0 ? 3 : 4;
        const int advance = lead < 0x80 ? 1 : 2;
        if (columns + advance > 92)
        {
            Text(x, y, line, 19);
            y += 29;
            line.clear();
            columns = 0;
        }
        line.append(value, i, bytes);
        columns += advance;
        i += bytes;
    }
    Text(x, y, line, 19);
}

void Box(Transform p, float w, float d, float h, Color color)
{
    const Point a = Project({p.x, p.y + d, p.z});
    const Point b = Project({p.x + w, p.y + d, p.z});
    const Point c = Project({p.x + w, p.y, p.z});
    const Point at = Project({p.x, p.y + d, p.z + h});
    const Point bt = Project({p.x + w, p.y + d, p.z + h});
    const Point ct = Project({p.x + w, p.y, p.z + h});
    Quad(a, b, bt, at, {color.r * .8f, color.g * .8f, color.b * .8f, color.a});
    Quad(b, c, ct, bt, {color.r * .65f, color.g * .65f, color.b * .65f, color.a});
    Floor({p.x, p.y, p.z + h}, w, d, color);
}

Actor& PlaceModel(const std::string& name, Transform p, ModelId model,
                  RenderLayer layer = RenderLayer::World, Actor* parent = nullptr)
{
    return scene.Place(
        name, p, layer,
        [model, name](const Actor&, const Transform& world)
        {
            Point s = Project(world);
            const bool leaving = name == "yuna/leaving";
            const Point look = combat.cast > 0 ? combat.castDirection : facingDirection;
            const auto& mesh = leaving ? models.GetYunaWalk(farewellTime)
                               : model == ModelId::Lumi && quest.step != QuestStep::Lumi
                                   ? models.GetFacing(model, look.x, look.y)
                                   : models.GetFacing(model, player.x - world.x, player.y - world.y);
            graphics->DrawModel(mesh, s.x, s.y, world.scale * Scale(), world.scale * Scale());
        },
        parent);
}

void Label(const std::string& name, Transform p, const std::string& text, Actor* parent = nullptr)
{
    scene.Place(
        name, p, RenderLayer::Overlay,
        [text](const Actor&, const Transform& world)
        {
            Point s = Project(world);
            graphics->Nameplate(s.x, s.y, text, 17 * Scale());
        },
        parent);
}

bool Walkable(Point p)
{
    Performance::Profiler::Get().Count("prologue.collision_checks");
    if (EndingSchool())
    {
        return SchoolLayout::Walkable(4, p.x, p.y);
    }
    if (story.IsHome())
    {
        return VillageInterior::Walkable(0, p.x, p.y);
    }
    const float margin = .22f;
    const float xmax = story.IsHome() || EndingSchool() ? 7.6f : 23.6f;
    const float ymax = story.IsHome() || EndingSchool() ? 7.6f : 13.6f;
    if (p.x < .4f || p.y < .4f || p.x > xmax || p.y > ymax)
    {
        return false;
    }
    if (EndingSchool())
    {
        return p.y >= 2;
    }
    if (story.IsHome())
    {
        for (const auto& box : roomObstacles)
        {
            if (p.x > box.x - margin && p.x < box.x + box.width + margin && p.y > box.y - margin &&
                p.y < box.y + box.depth + margin)
            {
                return false;
            }
        }
    }
    else if (InAlleyScene())
    {
        return p.x >= 1 && p.x <= 22 && p.y >= 5.5f && p.y <= 11.5f;
    }
    else
    {
        // The road and school entrance remain connected. Buildings are not jump-through.
        if ((p.x > 17 && p.x < 22 && p.y < 4.4f) || (!quest.active && Distance(p, yuna) < .55f))
        {
            return false;
        }
    }
    return true;
}

void BuildScene()
{
    Performance::Scope scope("cpu.prologue.static_scene_build_ms");
    scene.Clear();
    builtHome = story.IsHome();
    builtAlley = InAlleyScene();
    auto& root = scene.Place("environment", {}, RenderLayer::Ground);
    const int columns = EndingSchool() || builtHome ? 0 : 24;
    const int rows = builtHome || EndingSchool() ? 8 : 14;
    for (int y = 0; y < rows; ++y)
    {
        for (int x = 0; x < columns; ++x)
        {
            const bool road = builtAlley ? y >= 5 && y <= 11 : y >= 7 && y <= 10;
            scene.Place(
                "floor/" + std::to_string(y * columns + x), {float(x), float(y)},
                RenderLayer::Ground,
                [road](const Actor&, const Transform& world)
                {
                    const ModelId model = builtHome ? ModelId::FloorWood
                                          : road    ? ModelId::FloorStone
                                                    : ModelId::TerrainGrass;
                    Point p = Project({world.x + .5f, world.y + .5f});
                    graphics->DrawModel(models.Get(model), p.x, p.y, 1.26f * Scale(),
                                        1.26f * Scale());
                },
                &root);
        }
    }
    if (EndingSchool())
    {
        SchoolScene::Build(scene, 4,
                           [](ModelId model, const Transform& world)
                           {
                               const Point p = Project(world);
                               graphics->DrawModel(models.Get(model), p.x, p.y,
                                                   world.scale * 1.25f * Scale(),
                                                   world.scale * 1.25f * Scale());
                           },
                           *graphics, Project);
        Label("classroom/name", {12, 1, 125}, "다음 날 · 1학년 1반", &root);
    }
    else if (builtHome)
    {
        VillageInterior::Build(scene, 0,
                               [](ModelId model, const Transform& world)
                               {
                                   const Point p = Project(world);
                                   graphics->DrawModel(models.Get(model), p.x, p.y,
                                                       world.scale * 1.25f * Scale(),
                                                       world.scale * 1.25f * Scale());
                               });
    }
    else if (builtAlley)
    {
        // Keep scenery outside the existing investigation and combat corridor (y=5.5..11.5).
        // Short wall sections preserve ground-depth ordering without hiding the playable area.
        for (int i = 0; i < 11; ++i)
        {
            scene.Place(
                "alley/wall/" + std::to_string(i), {1.f + i * 2, 4.3f}, RenderLayer::World,
                [](const Actor&, const Transform& world)
                {
                    Box(world, 2.f, .45f, 90.f, {.55f, .55f, .65f});
                    Transform cap = world;
                    cap.z += 90.f;
                    Box(cap, 2.f, .5f, 5.f, {.72f, .71f, .77f});
                },
                &root);
            for (int side = 0; side < 2; ++side)
            {
                scene.Place(
                    "alley/curb/" + std::to_string(side * 11 + i), {1.f + i * 2, side ? 12.f : 5.f},
                    RenderLayer::World,
                    [](const Actor&, const Transform& world)
                    {
                        Box(world, 2.f, .18f, 5.f, {.53f, .54f, .62f});
                    },
                    &root);
            }
        }
        for (int i = 0; i < 3; ++i)
        {
            const float x = 2.f + i * 9;
            auto& lamp = PlaceModel("alley/lamp/" + std::to_string(i), {x, 5.1f},
                                    ModelId::StreetLamp, RenderLayer::World, &root);
            PlaceModel("alley/lamp/shadow/" + std::to_string(i), {}, ModelId::Shadow,
                       RenderLayer::Shadow, &lamp);
        }
        for (int i = 0; i < 2; ++i)
        {
            scene.Place(
                "alley/utility/" + std::to_string(i), {7.f + i * 10, 4.9f}, RenderLayer::World,
                [](const Actor&, const Transform& world)
                {
                    Box(world, .75f, .35f, 30.f, {.40f, .46f, .52f});
                    Transform panel = world;
                    panel.x += .1f;
                    panel.y += .36f;
                    panel.z += 5.f;
                    Box(panel, .55f, .03f, 20.f, {.57f, .63f, .66f});
                },
                &root);
        }
        for (int i = 0; i < 3; ++i)
        {
            const float x = 6.f + i * 7;
            PlaceModel("alley/tree/" + std::to_string(i), {x, 1.5f, 0, .8f},
                       NatureVisuals::Tree(x, 1.5f), RenderLayer::World, &root);
        }
        Label("alley/name", {2, 12.5f, 65}, "학교 뒤 골목 · 입구", &root);
    }
    else
    {
        PlaceModel("school", {19.5f, 4, 0, .85f}, ModelId::VillageSchool, RenderLayer::World,
                   &root);
        Label("school/name", {19.5f, 4, BuildingVisuals::Get(4).labelHeight * .85f}, "별빛 학교",
              &root);
        for (int i = 0; i < 8; ++i)
        {
            PlaceModel("tree/" + std::to_string(i),
                       {3.f + i * 2, 12.5f, 0, NatureVisuals::Scale(3.f + i * 2, 12.5f)},
                       NatureVisuals::Tree(3.f + i * 2, 12.5f), RenderLayer::World, &root);
        }
        for (int i = 0; i < 5; ++i)
        {
            PlaceModel("garden/" + std::to_string(i),
                       {3.f + i * 2.5f, 3, 0, NatureVisuals::Scale(3.f + i * 2.5f, 3)},
                       NatureVisuals::Tree(3.f + i * 2.5f, 3), RenderLayer::World, &root);
        }
        if (!quest.active)
        {
            auto& friendActor =
                PlaceModel("NPC_YUNA", {yuna.x, yuna.y}, ModelId::Yuna, RenderLayer::World, &root);
            PlaceModel("NPC_YUNA/shadow", {}, ModelId::Shadow, RenderLayer::Shadow, &friendActor);
            Label("NPC_YUNA/name", {0, 0, 83}, "유나 [E]", &friendActor);
        }
        else
        {
            const ModelId npcModels[] = {ModelId::Jisoo, ModelId::SchoolGuard, ModelId::StoreClerk};
            const char* names[] = {"지수", "학교 경비원", "편의점 직원"};
            for (int i = 0; i < 3; ++i)
            {
                const auto& objective = MainQuest::Objectives()[i];
                const auto id = "quest/npc/" + std::to_string(i);
                auto& npc = PlaceModel(id, {objective.x, objective.y}, npcModels[i],
                                       RenderLayer::World, &root);
                PlaceModel(id + "/shadow", {}, ModelId::Shadow, RenderLayer::Shadow, &npc);
                Label(id + "/name", {0, 0, 85}, names[i], &npc);
            }
            PlaceModel("store", {9, 7, 0, .85f}, ModelId::VillageStore, RenderLayer::World, &root);
            Label("store/name", {9, 7, 95}, "별빛 편의점", &root);
            Label("alley/entrance", {22, 12, 40}, "학교 뒤 골목 [E]", &root);
        }
        Label("road/sign", {8, 7, 28}, "학교 가는 길 →", &root);
    }
    scene.RetainSubtree(root);
}

void Reset()
{
    questTwoRequested = false;
    worldRequested = false;
    endingTime = farewellTime = lumiTalkTime = 0;
    story = Story{};
    quest = MainQuest::State{};
    combat = MainQuest::Combat{};
    enteredStep = QuestStep::Complete;
    questDialogue = false;
    player = {4, 4.5f};
    facing = 1;
    facingDirection = {.70710678f, -.70710678f};
    camera = player;
    cameraOffset = {0, 0};
    keys.fill(false);
    cameraKeys.fill(false);
    jumpHeight = jumpVelocity = walkFrame = time = 0;
    paused = moving = moved = ran = jumped = looked = false;
    BuildScene();
    Performance::Profiler::Get().Count("prologue.restarts");
}

void EnterQuestStep(bool restorePosition = false)
{
    if (!quest.active)
    {
        return;
    }
    const auto previous = enteredStep;
    enteredStep = quest.step;
    quest.progress.EnsureStorySupplies();
    combat.Enter(quest);
    transformTime = 0;
    questDialogue = false;
    farewellTime = 0;
    if (quest.step == QuestStep::Complete)
    {
        endingTime = quest.epilogueComplete ? 8.f : 0.f;
        endingContinueRequested = false;
    }
    if (restorePosition)
    {
        const auto& target = quest.Current();
        player = {target.x - 1.5f, target.y + .5f};
        if (quest.step == QuestStep::Escape)
        {
            player = {16, 8};
        }
        if (quest.step == QuestStep::Shadows || quest.step == QuestStep::Boss)
        {
            player = {4, 9};
        }
    }
    if (previous == QuestStep::Alley && quest.step == QuestStep::Fragment)
    {
        player = {2, 8};
    }
    if (EndingSchool())
    {
        player = {SchoolLayout::IntroPlayerX, SchoolLayout::IntroPlayerY};
    }
    if (builtAlley != InAlleyScene())
    {
        BuildScene();
    }
    jumpHeight = jumpVelocity = 0;
    cameraOffset = {0, 0};
    camera = player;
    Performance::Profiler::Get().Count("quest.step_entered");
}

void UpdateQuest(float dt)
{
    Performance::Scope scope("cpu.quest.story_update_ms");
    if (!quest.active && story.step == Step::Complete)
    {
        quest.active = true;
        BuildScene();
    }
    if (!quest.active)
    {
        return;
    }
    if (enteredStep != quest.step)
    {
        EnterQuestStep();
    }
    if (questDialogue || combat.Dead())
    {
        return;
    }
    if (quest.step == QuestStep::Report)
    {
        farewellTime += dt;
    }
    if (quest.step == QuestStep::Complete)
    {
        const bool wasSchool = EndingSchool();
        endingTime += dt;
        if (!wasSchool && EndingSchool())
        {
            player = {SchoolLayout::IntroPlayerX, SchoolLayout::IntroPlayerY};
            camera = {SchoolLayout::IntroPlayerX, 7.f};
            cameraOffset = {0, 0};
            jumpHeight = jumpVelocity = 0;
            BuildScene();
        }
        if (EndingSchool() && endingContinueRequested && quest.FinishEpilogue())
        {
            endingContinueRequested = false;
            questTwoRequested = true;
            keys.fill(false);
        }
        return;
    }
    if (quest.step == QuestStep::Escape && Distance(player, {3, 8}) < 1.2f)
    {
        quest.Emit(MainQuest::Event::Arrive);
    }
    if (quest.step == QuestStep::Transform)
    {
        transformTime += dt;
        if (transformTime >= 3)
        {
            quest.Emit(MainQuest::Event::Timer);
        }
    }
    if (enteredStep == quest.step)
    {
        combat.Update(dt, player, quest, Walkable);
    }
    if (enteredStep != quest.step)
    {
        EnterQuestStep();
    }
}

void Interact()
{
    if (quest.active && quest.step == QuestStep::Complete)
    {
        if (!EndingSchool())
        {
            endingContinueRequested = true;
            return;
        }
        if (quest.FinishEpilogue())
        {
            keys.fill(false);
        }
        if (quest.epilogueComplete)
        {
            questTwoRequested = true;
        }
        return;
    }
    if (quest.active)
    {
        if (combat.Dead())
        {
            return;
        }
        if (questDialogue)
        {
            questDialogue = false;
            quest.Emit(MainQuest::Event::Interact);
            EnterQuestStep();
            return;
        }
        const auto& target = quest.Current();
        if (quest.step == QuestStep::Report && farewellTime < 3)
        {
            return;
        }
        const Point position =
            quest.step == QuestStep::Report ? LumiPosition() : Point{target.x, target.y};
        if (quest.step != QuestStep::Complete && target.event == MainQuest::Event::Interact &&
            Distance(player, position) < 2.3f && jumpHeight <= 0)
        {
            questDialogue = true;
            moving = false;
        }
        return;
    }
    if (story.dialogueOpen)
    {
        story.AdvanceDialogue();
        Performance::Profiler::Get().Count("prologue.dialogue_advance");
        return;
    }
    if (jumpHeight > 0)
    {
        return;
    }
    if (story.step == Step::News && Distance(player, television) < 2.3f)
    {
        story.InteractNews();
    }
    else if (story.step == Step::LeaveHome && Distance(player, door) < 2.f)
    {
        story.LeaveHome();
        worldRequested = true;
        player = {2, 9};
        camera = player;
        cameraOffset = {0, 0};
        BuildScene();
    }
    else if (story.step == Step::TalkYuna && Distance(player, yuna) < 2.3f)
    {
        story.TalkYuna();
    }
}

void StatusBar(float x, float y, const std::string& label, float value, float maximum, Color color)
{
    const float ratio = (std::max)(0.f, (std::min)(1.f, value / (std::max)(1.f, maximum)));
    const float centerX = x + 11;
    const auto centeredText = [&](float baseline, const std::string& message, float size)
    {
        Text(centerX - graphics->MeasureText(message, size * Scale()) / (2 * Scale()),
             baseline, message, size, paper);
    };
    centeredText(y, label, 18);
    Panel(x, y + 12, 22, 280, {.20f, .22f, .30f, 1});
    Panel(x, y + 12 + 280 * (1 - ratio), 22, 280 * ratio, color);
    centeredText(y + 311,
                 std::to_string(int(value)) + "/" + std::to_string(int(maximum)), 14);
}

void DialoguePanel(const std::string& speaker, const std::string& message,
                   const char* prompt = "[E] 다음 / 확인")
{
    Panel(200, 430, 1010, 190, {.05f, .06f, .12f, .98f});
    Panel(200, 430, 5, 190, pink);
    Panel(225, 450, 230, 38, {.05f, .06f, .12f, 1});
    Text(240, 477, speaker, 23, pink);
    DialogueText(230, 522, message);
    Text(985, 600, prompt, 18, {.99f, .82f, .35f});
}

void DrawHud()
{
    Performance::Scope scope("cpu.story.hud_ms");
    const Color objectiveColor{.99f, .82f, .35f};
    const bool magicAvailable = quest.CanFight() && !EndingSchool();
    Panel(22, 20, 810, 164, {.08f, .10f, .18f, .94f});
    Panel(22, 20, 4, 164, objectiveColor);
    Text(42, 53,
         quest.epilogueComplete ? "1장 완료 · 다음 날 학교"
         : quest.active         ? "1장 · 연락이 끊긴 친구"
         : story.IsHome()       ? "프롤로그 · 평범한 아침"
                                : "프롤로그 · 학교의 소문",
         25, pink);
    Text(42, 87,
         quest.epilogueComplete ? "[E]로 학교에 숨어든 것 시작/이어하기"
         : quest.active         ? quest.Current().text
                                : story.Objective(),
         19, objectiveColor);
    if (quest.active)
    {
        Text(42, 121, "레벨 " + std::to_string(quest.progress.stats.level) + " · 경험치 " +
                          std::to_string(quest.progress.ExperienceInLevel()) + "/" +
                          std::to_string(Rpg::Progress::RequiredExperience(
                              quest.progress.stats.level)) + " · 골드 " +
                          std::to_string(quest.progress.coins), 17);
        Panel(22, 212, 152, 354, {.06f, .08f, .15f, .96f});
        StatusBar(55, 231, "체력", combat.health, float(quest.progress.stats.maxHealth), pink);
        StatusBar(119, 231, "마나", combat.mana, float(quest.progress.stats.maxMana),
                  {.52f, .65f, .98f});
        const std::string healthPotions = "[U] " + std::to_string(quest.progress.potions) + "개";
        const std::string manaPotions = "[I] " + std::to_string(quest.progress.manaPotions) + "개";
        Text(66 - graphics->MeasureText(healthPotions, 15 * Scale()) / (2 * Scale()),
             560, healthPotions, 15);
        Text(130 - graphics->MeasureText(manaPotions, 15 * Scale()) / (2 * Scale()),
             560, manaPotions, 15);
        Text(540, 121,
             "[U] 물약 " + std::to_string(quest.progress.potions) + "  ·  검은 조각 " +
                 std::to_string(quest.fragments),
             16);
        Text(42, 165, magicAvailable ? "별빛 마법소녀" : "평범한 학생 · 전투 비활성", 15, pink);
        if (quest.step == QuestStep::Shadows)
        {
            Text(290, 165, "그림자 처치 " + std::to_string(quest.defeated) + " / 3", 17,
                 objectiveColor);
        }
    }
    else
    {
        Text(42, 121, "레벨 " + std::to_string(quest.progress.stats.level) + " · 골드 " +
                          std::to_string(quest.progress.coins), 17);
        Text(42, 165, "평범한 학생 · 아직 마법이나 전투 능력이 없습니다", 15,
             {.70f, .77f, .86f});
    }

    if (magicAvailable)
    {
        Panel(852, 20, 406, 164, {.08f, .10f, .18f, .94f});
        Text(874, 53, "별빛 마법", 23, pink);
        Text(874, 86, "[J] 기본 공격 · 마나 " +
                          std::to_string(int(PlayerActions::AttackManaCost)), 18);
        Text(874, 125, "[K] 별빛 폭발 · 주변 · 마나 10", 17, pink);
        Text(874, 157, "[L] 별빛 낙하 · 전방 · 마나 8", 17, pink);
    }

    Panel(22, 710, 1236, 76, {.08f, .10f, .18f, .94f});
    Text(42, 740,
         magicAvailable
             ? "WASD 이동 · Space 점프 · J 공격 · K/L 스킬 · U/I 물약 · E 대화"
             : "WASD 이동 · Shift 달리기 · Space 점프 · E 상호작용",
         18);
    Text(
        42, 769,
        "방향키 카메라 · ESC 메뉴",
        15, pink);

    if (story.IsHome() && time < 7 && !story.dialogueOpen)
    {
        Panel(190, 520, 900, 70, {.10f, .16f, .24f, .95f});
        Text(220, 562, "TV 뉴스: 최근 도시에서 학생 실종 신고가 증가하고 있습니다.", 21);
    }
    Point target = quest.active               ? Point{quest.Current().x, quest.Current().y}
                   : story.step == Step::News ? television
                   : story.IsHome()           ? door
                                              : yuna;
    if (!story.dialogueOpen && !questDialogue &&
        ((quest.active && quest.step != QuestStep::Complete) || story.step < Step::AfterSchool))
    {
        const bool lumiTarget = quest.active &&
                                (quest.step == QuestStep::Lumi || quest.step == QuestStep::Report);
        if (lumiTarget)
        {
            target = LumiPosition();
        }
        Point p = Project({target.x, target.y, lumiTarget ? LumiHeight() + 88.f : 112.f});
        // Keep distant objectives inside the readable HUD area.
        p.x = (std::max)(120 * Scale(), (std::min)(width - 120 * Scale(), p.x));
        p.y = (std::max)(210 * Scale(), (std::min)(height - 220 * Scale(), p.y));
        graphics->Nameplate(
            p.x, p.y,
            Distance(player, target) <= 2.3f &&
                    (!quest.active || quest.Current().event == MainQuest::Event::Interact)
                ? (!quest.active && story.step == Step::News
                       ? "TV 뉴스 보기 [E]"
                       : story.step == Step::LeaveHome && !quest.active ? "집 밖으로 [E]"
                                                                         : "[E] 상호작용")
                : (story.step == Step::LeaveHome && !quest.active ? "집 출구" : "목표"),
            16 * Scale(), 0, 0, 0, true);
    }
    if (story.dialogueOpen)
    {
        const auto line = story.CurrentLine();
        DialoguePanel(line.speaker, line.text);
    }
    if (questDialogue)
    {
        DialoguePanel(quest.Current().speaker, quest.Current().dialogue);
    }
    if (lumiTalkTime > 0 && LumiPresent() && !questDialogue)
    {
        DialoguePanel("루미", "내가 옆을 지킬게. 악몽이 붉은 예고를 띄우면 먼저 피하자!",
                      "[F] 닫기");
    }
    if (story.step == Step::AfterSchool)
    {
        Panel(0, 0, 1280, 800, {.07f, .06f, .13f, .96f});
        Text(450, 373, "그리고, 방과 후", 36, pink);
        Text(350, 423, "종이 울리고 교실 밖으로 노을이 번집니다.", 23);
    }
    if (quest.active && quest.step == QuestStep::Complete)
    {
        if (endingTime < 4)
        {
            Panel(0, 0, 1280, 800, {.06f, .07f, .14f, .97f});
            Text(360, 340, "유나는 무사히 집으로 돌아갔다.", 28, pink);
            Text(360, 392, "그리고 다음 날, 학교…", 25);
            Text(230, 470, "퀘스트 보상 · 검은 조각 +3 / 경험치 +" +
                              std::to_string(Rpg::AlleyQuestExperience) + " / 골드 +100", 20);
            Text(230, 510,
                 "현재 레벨 " + std::to_string(quest.progress.stats.level) + " · 경험치 " +
                     std::to_string(quest.progress.ExperienceInLevel()) + "/" +
                     std::to_string(Rpg::Progress::RequiredExperience(
                         quest.progress.stats.level)),
                 20, pink);
        }
        else if (!quest.epilogueComplete)
        {
            Panel(150, 440, 980, 160, {.08f, .07f, .16f, .96f});
            Text(180, 480, "나", 25, pink);
            Text(180, 525, "어제 주운 검은 조각이 아직 따뜻해. 루미에게 물어봐야겠다.", 24);
            Text(180, 568, "[E] 계속 · 다음 퀘스트 시작", 18);
        }
        else
        {
            Panel(320, 220, 850, 90, {.08f, .07f, .16f, .94f});
            Text(340, 256, "#18 완료 · 새 퀘스트: 학교에 숨어든 것", 23, objectiveColor);
            Text(340, 290, "[E]로 학교 내부 조사와 체육관 전투로 이어집니다.", 18);
        }
    }
    if (quest.active && quest.step == QuestStep::Transform)
    {
        Panel(320, 440, 640, 90, {.17f, .08f, .25f, .92f});
        Text(365, 490, "별빛이 깨어납니다… 첫 변신!", 28, pink);
    }
    if (quest.active && combat.Dead())
    {
        Panel(260, 300, 760, 220, {.10f, .04f, .12f, .97f});
        Text(300, 356, "쓰러졌습니다", 30, pink);
        Text(300, 405, "[E] 다시 도전", 23);
        Text(300, 450, "[M] 마을로 돌아가기 · 물약 정비", 23);
    }
    else if (paused)
    {
        Panel(260, 245, 760, 320, {.06f, .07f, .13f, .98f});
        Text(310, 305, "프롤로그 일시정지", 30, pink);
        Text(310, 365, quest.active ? "ESC 계속하기 / E 현재 단계 재시도" : "ESC 계속하기",
             23);
    }
}

void Circle(Transform p, float radius, Color color)
{
    for (int i = 0; i < 32; ++i)
    {
        const float a = i * 6.2831853f / 32;
        const float b = (i + 1) * 6.2831853f / 32;
        Triangle(Project(p), Project({p.x + std::cos(a) * radius, p.y + std::sin(a) * radius, p.z}),
                 Project({p.x + std::cos(b) * radius, p.y + std::sin(b) * radius, p.z}), color);
    }
}

void PlaceGlow(const std::string& id, Transform pose, float size, Actor* parent = nullptr,
               RenderLayer layer = RenderLayer::World)
{
    scene.Place(
        id, pose, layer,
        [size](const Actor&, const Transform& world)
        {
            Point p = Project(world);
            const float s = size * Scale();
            graphics->Effect(p.x - s * .5f, p.y - s * .5f, s, s, time, 2);
        },
        parent);
}

void DrawQuestActors()
{
    Performance::Scope scope("cpu.quest.actor_sync_ms");
    if (EndingSchool())
    {
        const Point position = LumiPosition();
        auto& lumi =
            PlaceModel("ending/lumi", {position.x, position.y, LumiHeight()}, ModelId::Lumi);
        Label("ending/lumi/name", {0, 0, 60},
              quest.epilogueComplete ? "루미 [F]" : "루미", &lumi);
        if (!quest.epilogueComplete)
        {
            auto& shard = PlaceModel("ending/fragment", {player.x - .5f, player.y, 29, 1.1f},
                                     ModelId::BlackFragment);
            PlaceGlow("ending/fragment/glow", {}, 22 + 6 * std::sin(time * 9), &shard);
        }
        return;
    }
    if (!InAlleyScene())
    {
        return;
    }
    if (quest.step == QuestStep::Fragment)
    {
        auto& shard = PlaceModel("clue/fragment", {5, 8, 24, 1.1f}, ModelId::BlackFragment);
        PlaceGlow("clue/fragment/glow", {0, 0, 10}, 25, &shard);
    }
    if (quest.step <= QuestStep::Bag)
    {
        PlaceModel("clue/bag", {10, 8}, ModelId::YunaBag);
    }
    if (quest.step <= QuestStep::CheckYuna)
    {
        auto& friendActor =
            PlaceModel("alley/yuna", {17, 8},
                       quest.step == QuestStep::CheckYuna ? ModelId::Yuna : ModelId::YunaFallen);
        PlaceModel("alley/yuna/shadow", {}, ModelId::Shadow, RenderLayer::Shadow, &friendActor);
        Label("alley/yuna/name", {0, 0, 75}, "유나", &friendActor);
    }
    if (quest.step == QuestStep::Report && farewellTime < 3)
    {
        PlaceModel("yuna/leaving", {17 - farewellTime * 5, 8}, ModelId::Yuna);
    }
    if (quest.step >= QuestStep::Lumi)
    {
        const Point p = LumiPosition();
        auto& lumi = PlaceModel("lumi", {p.x, p.y, LumiHeight()}, ModelId::Lumi);
        Label("lumi/name", {0, 0, 60},
              quest.step == QuestStep::Lumi ? "루미" : "루미 [F]", &lumi);
    }
    if (quest.step >= QuestStep::Escape && quest.step <= QuestStep::Boss)
    {
        scene.Place("alley/seal", {1, 5.5f}, RenderLayer::World,
                    [](const Actor&, const Transform& world)
                    {
                        Box(world, .1f, 6, 80, {.51f, .22f, .64f, .5f});
                    });
    }
    for (size_t i = 0; i < combat.enemies.size(); ++i)
    {
        const auto enemy = combat.enemies[i];
        if (enemy.health <= 0)
        {
            continue;
        }
        const auto id = "enemy/" + std::to_string(i);
        const float lift = enemy.boss && enemy.pattern == 2 && enemy.phase == 1
                               ? std::sin((1.1f - enemy.timer) / 1.1f * 3.14159f) * 55
                               : 0;
        auto& actor =
            PlaceModel(id, {enemy.position.x, enemy.position.y, lift},
                       MonsterAnimation::FacingModel(
                           enemy.boss ? 10 : 1, time,
                           enemy.boss ? MonsterAnimation::BossMotion(enemy.phase, enemy.timer)
                                      : enemy.attackMotion,
                           enemy.facing.x, enemy.facing.y));
        PlaceModel(id + "/shadow", {0, 0, -lift}, ModelId::Shadow, RenderLayer::Shadow, &actor);
        Label(id + "/hp", {0, 0, enemy.boss ? 110.f : 70.f},
              std::string(enemy.boss ? "그림자 포식자 " : "그림자 ") +
                  std::to_string(int(enemy.health)),
              &actor);
        if (enemy.boss && enemy.phase == 1)
        {
            const Point aim = enemy.pattern == 0 ? enemy.position : enemy.aim;
            scene.Place(id + "/warning", {aim.x, aim.y, 1}, RenderLayer::Shadow,
                        [enemy](const Actor&, const Transform& world)
                        {
                            Circle(world, enemy.pattern == 0 ? 2.4f : 2.f,
                                   {.95f, .15f, .22f, .32f + .12f * std::sin(time * 15)});
                            if (enemy.pattern == 1)
                            {
                                for (int j = 0; j < 6; ++j)
                                {
                                    const float t = j / 5.f;
                                    Circle({enemy.position.x + (enemy.aim.x - enemy.position.x) * t,
                                            enemy.position.y + (enemy.aim.y - enemy.position.y) * t,
                                            1},
                                           .65f, {.95f, .15f, .22f, .25f});
                                }
                            }
                        });
        }
    }
    for (const auto& shot : combat.shots)
    {
        auto pose = CharacterVisual::FacingSpellPose(shot.position.x, shot.position.y, shot.age,
                                                     shot.wandFacing.x, shot.wandFacing.y, 40);
        pose.z += shot.launchHeight * (1 - (std::min)(1.f, shot.age / .18f));
        PlaceGlow("shot/" + std::to_string(shot.id), pose, CharacterVisual::SpellSize);
    }
    CombatEffects::Spells(scene, *graphics, combat, Scale(), Project);
}
} // namespace

void Initialize(Renderer* renderer)
{
    graphics = renderer;
    models.Initialize();
    Reset();
}

void Resize(int w, int h)
{
    width = (std::max)(1, w);
    height = (std::max)(1, h);
}

bool QuestTwoStart(Rpg::Progress& progress, int& fragments)
{
    if (!quest.active || !quest.epilogueComplete || !quest.rewardClaimed)
    {
        return false;
    }
    progress = quest.progress;
    fragments = quest.fragments;
    return true;
}

bool ConsumeQuestTwoRequest()
{
    bool requested = questTwoRequested;
    questTwoRequested = false;
    return requested;
}

bool TransformationUnlocked()
{
    return quest.CanFight();
}

bool ConsumeWorldRequest()
{
    const bool requested = worldRequested;
    worldRequested = false;
    return requested;
}

bool Defeated()
{
    return quest.active && combat.Dead();
}

const Rpg::Progress& Progress()
{
    return quest.progress;
}

const char* QuestTitle()
{
    return quest.epilogueComplete ? "2장 · 학교에 숨어든 것"
           : quest.active       ? "1장 · 연락이 끊긴 친구"
                                : "프롤로그 · 평범한 아침";
}

void SyncGrowth(const Rpg::Progress& source)
{
    const auto previous = quest.progress.stats;
    quest.progress.SyncGrowth(source);
    if (!combat.Dead())
    {
        combat.health += quest.progress.stats.maxHealth - previous.maxHealth;
        combat.mana += quest.progress.stats.maxMana - previous.maxMana;
    }
}

void SetMonitorSupplies(const Rpg::Progress& source)
{
    quest.progress.coins = source.coins;
    quest.progress.potions = source.potions;
    quest.progress.manaPotions = source.manaPotions;
}

void SetMonitorQuest(bool mainOneComplete, const Rpg::Progress& progress)
{
    Reset();
    story.step = Step::Complete;
    quest.active = true;
    quest.progress = progress;
    if (mainOneComplete)
    {
        quest.step = QuestStep::Complete;
        quest.fragments = 4;
        quest.rewardClaimed = true;
        quest.epilogueComplete = true;
    }
    EnterQuestStep(true);
}

void Restock(int healthPotions, int manaPotions)
{
    quest.progress.potions = healthPotions;
    quest.progress.manaPotions = manaPotions;
    EnterQuestStep(true);
}

void ResumeFromWorld()
{
    Pause();
    if (story.step == Step::ReachSchool)
    {
        player = {yuna.x, yuna.y + 1};
        camera = player;
        story.ReachSchool();
    }
    paused = false;
}

bool WorldObjective(float& x, float& y, int& person, std::string& objective)
{
    const auto& buildings = CoastalWorld::Buildings();
    const auto& school = buildings[1];
    x = CoastalWorld::DoorX(school);
    y = CoastalWorld::DoorY(school) + 2;
    person = 0;
    if (!quest.active && (story.step == Step::ReachSchool || story.step == Step::TalkYuna))
    {
        objective = "학교 앞 유나에게 다가가 [E]로 대화하세요.";
        return true;
    }
    if (!quest.active || quest.step > QuestStep::Alley)
    {
        return false;
    }
    person = int(quest.step) + 1;
    objective = quest.Current().text;
    if (quest.step == QuestStep::Guard)
    {
        x = TownPopulation::GuardX;
        y = TownPopulation::GuardY;
    }
    else if (quest.step == QuestStep::Clerk)
    {
        x = CoastalWorld::DoorX(buildings[2]);
        y = CoastalWorld::DoorY(buildings[2]) + 1;
        objective = "마을의 별빛 편의점으로 가서 직원에게 [E]로 물어보세요.";
    }
    else if (quest.step == QuestStep::Alley)
    {
        x = 42;
        y = 10;
    }
    return true;
}

std::string InteractWorld()
{
    if (!quest.active)
    {
        story.ReachSchool();
        if (!story.dialogueOpen)
        {
            story.TalkYuna();
        }
        else
        {
            story.AdvanceDialogue();
        }
        if (story.dialogueOpen)
        {
            const auto line = story.CurrentLine();
            return std::string(line.speaker) + ": " + line.text + " [E]";
        }
        story.step = Step::Complete;
        quest.active = true;
        EnterQuestStep();
        return "수업이 끝났습니다. 학교 앞 지수가 유나를 찾고 있습니다.";
    }
    if (quest.step <= QuestStep::Alley)
    {
        const std::string dialogue =
            std::string(quest.Current().speaker) + ": " + quest.Current().dialogue;
        quest.Emit(MainQuest::Event::Interact);
        EnterQuestStep();
        return dialogue;
    }
    return "";
}

WorldMonitor::Scene MonitorSnapshot()
{
    WorldMonitor::Scene snapshot;
    snapshot.id = "story";
    snapshot.name = QuestTitle();
    snapshot.paused = paused;
    snapshot.objective = quest.epilogueComplete ? "#18 완료 / 다음 퀘스트 활성화"
                         : quest.active         ? quest.Current().text
                                                : story.Objective();
    std::string location = story.IsHome()   ? "주인공의 방"
                           : EndingSchool() ? "다음 날 · 1학년 1반"
                           : InAlleyScene() ? "학교 뒤 골목"
                                            : "학교/마을 거리";
    std::string mood = quest.CanFight() && quest.step <= QuestStep::Boss ? "전투 중"
                       : quest.active && quest.step == QuestStep::Escape ? "도주 중"
                       : quest.epilogueComplete                          ? "새로운 이상 징후"
                                                                         : "학생 실종으로 불안";
    snapshot.towns.push_back(
        {"story_region",
         location,
         mood,
         {"학생 실종 신고가 늘고 있다.", "마지막 목격 장소는 학교 뒤 골목이다."}});
    auto add =
        [&](const char* id, const char* name, const std::string& state, Point p, bool present)
    {
        snapshot.npcs.push_back({id, name, state, p.x, p.y, 0, present});
    };
    if (!quest.active)
    {
        add("NPC_YUNA", "유나", story.dialogueOpen && !story.IsHome() ? "대화 중" : "등교 대기",
            yuna, !story.IsHome());
    }
    else
    {
        bool outside = !InAlleyScene() && !EndingSchool();
        const char* ids[] = {"NPC_JISOO", "NPC_GUARD", "NPC_CLERK"};
        const char* names[] = {"지수", "학교 경비원", "편의점 직원"};
        for (int i = 0; i < 3; ++i)
        {
            const auto& objective = MainQuest::Objectives()[i];
            add(ids[i], names[i],
                !outside                                ? "현재 지역 밖"
                : questDialogue && int(quest.step) == i ? "대화 중"
                                                        : "대기",
                {objective.x, objective.y}, outside);
        }
        const bool leaving = quest.step == QuestStep::Report && farewellTime < 3;
        const bool yunaPresent = InAlleyScene() && (quest.step <= QuestStep::CheckYuna || leaving);
        add("NPC_YUNA", "유나",
            leaving                              ? "귀가 중"
            : quest.step < QuestStep::Fragment   ? "실종"
            : quest.step < QuestStep::CheckYuna  ? "쓰러짐"
            : quest.step == QuestStep::CheckYuna ? "구조됨"
                                                 : "귀가",
            leaving ? Point{17 - farewellTime * 5, 8} : Point{17, 8}, yunaPresent);
        const bool lumiPresent = LumiPresent();
        const bool lumiSpeaking =
            questDialogue && lumiPresent && std::string(quest.Current().speaker) == "루미";
        add("NPC_LUMI", "루미",
            !lumiPresent   ? "현재 지역 밖"
            : lumiSpeaking ? "대화 중"
            : quest.step == QuestStep::Lumi ? "안내 대기"
                                           : "동행 중",
            LumiPosition(), lumiPresent);
        snapshot.npcs.back().z = LumiHeight();
    }
    for (const auto& enemy : combat.enemies)
    {
        enemy.health > 0 ? ++snapshot.mobsAlive : ++snapshot.mobsDead;
    }
    return snapshot;
}

void Pause()
{
    keys.fill(false);
    cameraKeys.fill(false);
    moving = false;
    paused = true;
}

void Key(unsigned char key, bool down)
{
    if (key >= 'A' && key <= 'Z')
    {
        key = key - 'A' + 'a';
    }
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
        cameraKeys.fill(false);
        return;
    }
    if (Defeated() && key == CombatKeys::ReturnToTown)
    {
        worldRequested = true;
        keys.fill(false);
        return;
    }
    if (key == CombatKeys::Retry && quest.active && (paused || combat.Dead()))
    {
        EnterQuestStep(true);
        keys.fill(false);
        cameraKeys.fill(false);
        paused = false;
        return;
    }
    if (paused || (quest.active && (combat.Dead() || quest.step == QuestStep::Transform)) ||
        (!quest.active && story.step >= Step::AfterSchool))
    {
        return;
    }
    if (key == 'e')
    {
        Interact();
    }
    else if (quest.active && quest.step == QuestStep::Complete && !quest.epilogueComplete)
    {
        return;
    }
    else if (key == 'f' && LumiPresent() && quest.step != QuestStep::Lumi && !questDialogue)
    {
        lumiTalkTime = lumiTalkTime > 0 ? 0.f : 3.5f;
    }
    else if (!story.dialogueOpen && !questDialogue && quest.active && key == CombatKeys::HealthPotion)
    {
        combat.UsePotion(quest);
    }
    else if (!story.dialogueOpen && !questDialogue && quest.CanFight() && !EndingSchool() &&
             key == CombatKeys::ManaPotion && !combat.Dead())
    {
        combat.actions.UseManaPotion(combat.mana, float(quest.progress.stats.maxMana),
                                     quest.progress.manaPotions);
    }
    else if (!story.dialogueOpen && !questDialogue && quest.CanFight() && !EndingSchool() &&
             key == CombatKeys::Burst)
    {
        combat.Burst(player, quest);
    }
    else if (!story.dialogueOpen && !questDialogue && quest.CanFight() && !EndingSchool() &&
             key == CombatKeys::Starfall)
    {
        combat.Starfall(player, facingDirection, quest, Walkable);
    }
    else if (key == ' ' && !story.dialogueOpen && !questDialogue && jumpHeight == 0)
    {
        jumpVelocity = 180;
        jumped = true;
    }
}

void CameraKey(int key, bool down)
{
    const int codes[] = {GLFW_KEY_LEFT, GLFW_KEY_RIGHT, GLFW_KEY_UP, GLFW_KEY_DOWN};
    for (int i = 0; i < 4; ++i)
    {
        if (key == codes[i])
        {
            cameraKeys[i] = down;
        }
    }
}

void Update(float dt)
{
    Performance::Scope scope("cpu.prologue.update_ms");
    if (paused)
    {
        return;
    }
    time += dt;
    lumiTalkTime = (std::max)(0.f, lumiTalkTime - dt);
    story.Update(dt);
    UpdateQuest(dt);
    moving = false;
    if (!story.dialogueOpen && !questDialogue && !combat.Dead() &&
        !(quest.active && quest.step == QuestStep::Complete && !quest.epilogueComplete) &&
        (story.step < Step::AfterSchool || (quest.active && quest.step != QuestStep::Transform)))
    {
        const float horizontal = float(keys['d']) - float(keys['a']);
        const float vertical = float(keys['s']) - float(keys['w']);
        const float length = std::hypot(horizontal, vertical);
        if (length > 0)
        {
            // Screen-direction input converted into world axes, independently of the camera.
            const bool running = RunHeld();
            const float speed = (running ? 5.0f : 2.8f) * dt / (length * 1.41421356f);
            Point next = {player.x + (horizontal + vertical) * speed,
                          player.y + (vertical - horizontal) * speed};
            const Point before = player;
            facingDirection = {(horizontal + vertical) / (length * 1.41421356f),
                               (vertical - horizontal) / (length * 1.41421356f)};
            if (Walkable({next.x, player.y}))
            {
                player.x = next.x;
            }
            if (Walkable({player.x, next.y}))
            {
                player.y = next.y;
            }
            moving = Distance(before, player) > .0001f;
            moved = moved || moving;
            ran = ran || (moving && running);
            if (horizontal != 0)
            {
                facing = horizontal < 0 ? -1.f : 1.f;
            }
            walkFrame += dt * (running ? 13 : 9);
        }
        const float cx = float(cameraKeys[1]) - float(cameraKeys[0]);
        const float cy = float(cameraKeys[3]) - float(cameraKeys[2]);
        cameraOffset.x = (std::max)(-3.f, (std::min)(3.f, cameraOffset.x + (cx + cy) * dt * 3));
        cameraOffset.y = (std::max)(-3.f, (std::min)(3.f, cameraOffset.y + (cy - cx) * dt * 3));
        looked = looked || cx != 0 || cy != 0;
        if (quest.CanFight() && !EndingSchool() && keys[CombatKeys::Attack])
        {
            combat.Attack(player, facingDirection, quest, jumpHeight, Walkable);
        }
        if (story.step == Step::ReachSchool && Distance(player, yuna) < 3)
        {
            story.ReachSchool();
        }
    }
    if (jumpVelocity != 0 || jumpHeight > 0)
    {
        jumpVelocity -= 480 * dt;
        jumpHeight = (std::max)(0.f, jumpHeight + jumpVelocity * dt);
        if (jumpHeight == 0)
        {
            jumpVelocity = 0;
        }
    }
    const float follow = 1 - std::exp(-8 * dt);
    camera.x += (player.x + cameraOffset.x - camera.x) * follow;
    const float focusY = EndingSchool() && !quest.epilogueComplete ? player.y - 2.f : player.y;
    camera.y += (focusY + cameraOffset.y - camera.y) * follow;
    Performance::Profiler::Get().Gauge("prologue.story_step", static_cast<int>(story.step));
}

void Draw()
{
    Performance::Scope scope("cpu.prologue.draw_ms");
    scene.BeginSync();
    if (builtHome != story.IsHome())
    {
        BuildScene();
    }
    auto& actor = scene.Place("player", {player.x, player.y}, RenderLayer::World);
    PlaceModel("player/shadow", {}, ModelId::Shadow, RenderLayer::Shadow, &actor);
    auto model =
        quest.CanFight() && !EndingSchool()
            ? static_cast<ModelId>(CharacterVisual::FrameIndex(combat.cast, moving, walkFrame))
            : static_cast<ModelId>(static_cast<int>(ModelId::StudentIdle) +
                                   (moving ? 1 + int(walkFrame) % 4 : 0));
    const bool transforming = quest.active && quest.step == QuestStep::Transform;
    const auto morph = Transformation::Sample(transformTime, facingDirection.x, facingDirection.y);
    if (transforming)
    {
        model = morph.model;
    }
    scene.Place(
        "player/body", {0, 0, jumpHeight + (transforming ? morph.lift : 0)}, RenderLayer::World,
        [model, transforming, morph](const Actor&, const Transform& world)
        {
            Point p = Project(world);
            const float direction =
                quest.CanFight() && combat.cast > 0 ? (combat.castMirror ? -1.f : 1.f) : facing;
            const Point look = transforming      ? Point{morph.x, morph.y}
                               : combat.cast > 0 ? combat.castDirection
                                                 : facingDirection;
            graphics->DrawModel(models.GetFacing(model, look.x, look.y), p.x, p.y,
                                Scale() * (models.loadedFromResource ? 1.f : direction), Scale());
        },
        &actor);
    if (quest.CanFight() && !EndingSchool())
    {
        auto& wand = scene.Place(
            "player/wand",
            CharacterVisual::FacingSocket(
                combat.cast > 0, combat.cast > 0 ? combat.castDirection.x : facingDirection.x,
                combat.cast > 0 ? combat.castDirection.y : facingDirection.y, 40),
            RenderLayer::World, {}, &actor);
        wand.local.z += jumpHeight;
        if (combat.cast > 0)
        {
            PlaceGlow("player/wand/flash", {}, 24, &wand);
        }
    }
    if (quest.active && quest.step == QuestStep::Transform)
    {
        PlaceGlow("player/transform", {0, 0, 40}, morph.glow, &actor, RenderLayer::Shadow);
    }
    DrawQuestActors();
    CombatEffects::DamagePopups(scene, *graphics, combat.damageNumbers, Scale(), Project);
    if (!quest.active && story.step == Step::LeaveHome)
    {
        const bool ready = Distance(player, door) < 2.f && jumpHeight <= 0;
        scene.Place("home/exit/marker", {door.x, door.y, 2}, RenderLayer::Shadow,
                    [ready](const Actor&, const Transform& p)
                    {
                        Floor({p.x - .34f, p.y - .34f, p.z}, .68f, .68f,
                              {.22f, .17f, .25f, 1.f});
                        Floor({p.x - .27f, p.y - .27f, p.z}, .54f, .54f,
                              ready ? Color{1.f, .9f, .61f, 1.f} : Color{.96f, .77f, .38f, 1.f});
                    });
    }
    CombatEffects::Recovery(scene, *graphics, actor, combat.actions, jumpHeight, Scale(), Project);
    scene.Place("sunset", {}, RenderLayer::UserInterface,
                [](const Actor&, const Transform&)
                {
                    if (story.step == Step::Complete && !EndingSchool())
                    {
                        Panel(0, 0, 1280, 800, {.86f, .35f, .16f, .17f});
                    }
                });
    scene.Place("ui", {}, RenderLayer::UserInterface,
                [](const Actor&, const Transform&)
                {
                    DrawHud();
                });
    scene.Place("diagnostics", {}, RenderLayer::UserInterface,
                [](const Actor&, const Transform&)
                {
                    // Performance counters remain available in logs and the browser monitor.
                });
    scene.EndSync();
    graphics->BeginWorld();
    scene.Render(RenderLayer::Background, RenderLayer::Overlay,
                 [](const Transform& world)
                 {
                     Point p = Project(world);
                     const float margin = 300 * Scale();
                     return p.x > -margin && p.x < width + margin && p.y > -margin &&
                            p.y < height + margin;
                 });
    graphics->EndWorld(time);
    scene.Render(RenderLayer::UserInterface, RenderLayer::UserInterface);
    graphics->Flush();
}

} // namespace Prologue
