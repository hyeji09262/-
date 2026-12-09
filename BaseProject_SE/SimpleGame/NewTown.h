#pragma once

#include <array>
#include <cmath>
#include "CharacterVisual.h"
#include "GameInput.h"
#include "MainQuest.h"
#include "PrimitiveModels.h"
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

inline void Open(Renderer& renderer, const Hunting::PrimitiveModels& visualModels)
{
    graphics = &renderer;
    models = &visualModels;
    player = camera = {8, 32};
    facing = {-.7071f, -.7071f};
    paused = false;
    exitRequested = false;
    moving = false;
    keys.fill(false);
    message = "구름 마을에 도착했습니다. 주민에게 [E]로 말을 걸어 보세요.";
    messageTime = 5.f;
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
    else if (key == 'e' && !paused)
    {
        if (Distance(player, {8, 31}) < 2.5f)
        {
            exitRequested = true;
            return;
        }
        for (const auto& resident : residents)
        {
            if (Distance(player, {resident.x, resident.y}) < 2.3f)
            {
                message = std::string(resident.name) + ": " + resident.line;
                messageTime = 5.f;
                break;
            }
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
    scene.Place("hero", {player.x, player.y}, RenderLayer::World,
                [](const Actor&, const Transform& p)
                {
                    const ModelId frame = static_cast<ModelId>(
                        CharacterVisual::FrameIndex(0.f, moving, walkFrame));
                    Model(p, frame, facing);
                });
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
    graphics->Text(title.x, title.y, "구름 마을 · 티켓으로 연결된 새 지역", 23 * Scale(),
                   .98f, .91f, .75f);
    if (messageTime > 0)
    {
        const Point note = Screen(35, 92);
        graphics->Text(note.x, note.y, message, 17 * Scale(), 1, .95f, .83f);
    }
    graphics->Flush();
}

inline bool ConsumeExit()
{
    const bool result = exitRequested;
    exitRequested = false;
    return result;
}

inline WorldMonitor::Scene MonitorSnapshot(bool questComplete, bool ticketOwned)
{
    WorldMonitor::Scene snapshot;
    snapshot.id = "new_town";
    snapshot.name = "구름 마을";
    snapshot.paused = paused;
    snapshot.objective = !questComplete ? "5장 별빛역 사건 완료 후 개방"
                         : !ticketOwned ? "별빛역 승차권 발매기에서 100골드 티켓 구매"
                                        : "광장과 주민을 둘러보고 구름역에서 돌아가세요.";
    WorldMonitor::Town town;
    town.id = "cloud_town";
    town.name = "구름 마을";
    town.population = int(residents.size());
    town.atmosphere = "밝고 활기찬 시장 · 별 관측소에서 악몽 경계";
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
    return snapshot;
}
} // namespace NewTown
