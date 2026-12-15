#include "stdafx.h"
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include "PrimitiveModels.h"
#include "RuntimeFiles.h"
#include "CharacterVisual.h"
#include "BuildingVisuals.h"

namespace Hunting
{
namespace
{
using Mesh = std::vector<Renderer::ModelVertex>;

struct Color
{
    float r, g, b, a;
};

void Triangle(Mesh& mesh, float x1, float y1, float x2, float y2, float x3, float y3, Color c)
{
    mesh.push_back({x1, y1, c.r, c.g, c.b, c.a});
    mesh.push_back({x2, y2, c.r, c.g, c.b, c.a});
    mesh.push_back({x3, y3, c.r, c.g, c.b, c.a});
}

void Rect(Mesh& mesh, float x, float y, float width, float height, Color color)
{
    Triangle(mesh, x, y, x + width, y, x + width, y + height, color);
    Triangle(mesh, x, y, x + width, y + height, x, y + height, color);
}

void Ellipse(Mesh& mesh, float x, float y, float width, float height, Color color)
{
    for (int i = 0; i < 20; ++i)
    {
        float a = i * 6.2831853f / 20;
        float b = (i + 1) * 6.2831853f / 20;
        Triangle(mesh, x, y, x + std::cos(a) * width, y + std::sin(a) * height,
                 x + std::cos(b) * width, y + std::sin(b) * height, color);
    }
}

void Star(Mesh& mesh, float x, float y, float radius, Color color)
{
    for (int i = 0; i < 10; ++i)
    {
        float a = -1.5707963f + i * .6283185f;
        float b = a + .6283185f;
        float r1 = i % 2 == 0 ? radius : radius * .45f;
        float r2 = i % 2 == 0 ? radius * .45f : radius;
        Triangle(mesh, x, y, x + std::cos(a) * r1, y + std::sin(a) * r1, x + std::cos(b) * r2,
                 y + std::sin(b) * r2, color);
    }
}

std::uint32_t Hash(std::uint32_t value, const void* data, size_t size)
{
    const auto* bytes = static_cast<const unsigned char*>(data);
    for (size_t i = 0; i < size; ++i)
    {
        value = (value ^ bytes[i]) * 16777619u;
    }
    return value;
}

} // namespace

const std::vector<Renderer::ModelVertex>& PrimitiveModels::Get(ModelId id) const
{
    return m_Models[static_cast<int>(id)];
}

void PrimitiveModels::Initialize()
{
    if (m_Initialized)
    {
        return;
    }
    Performance::Scope scope("cpu.assets.models_initialize_ms");
    loadedFromResource = LoadResource();
    if (loadedFromResource)
    {
        loadedFromFile = true;
    }
    else
    {
        std::cerr << "Resource mesh pack missing or invalid: resource/runtime/school_models.bin\n";
        Performance::Profiler::Get().Count("assets.resource_fallback_count");
        loadedFromFile = Load();
        if (!loadedFromFile)
        {
            Generate();
            storedToFile = Save();
        }
    }
    // Keep the floor neutral so skin and warm furniture remain easy to distinguish.
    auto& floor = m_Models[static_cast<int>(ModelId::FloorWood)];
    for (auto& vertex : floor)
    {
        const float shade = (vertex.r + vertex.g + vertex.b) / 3.f;
        vertex.r = (std::min)(1.f, .76f + shade * .12f);
        vertex.g = (std::min)(1.f, .71f + shade * .12f);
        vertex.b = (std::min)(1.f, .62f + shade * .11f);
    }

    auto& fire = m_Models[static_cast<int>(ModelId::Campfire)];
    fire.clear();
    Ellipse(fire, 0, -2, 19, 7, {.25f, .23f, .25f, 1});
    Rect(fire, -14, -8, 28, 5, {.34f, .20f, .13f, 1});
    Rect(fire, -11, -10, 22, 3, {.59f, .34f, .19f, 1});
    Triangle(fire, -8, -9, 0, -38, 7, -9, {.97f, .47f, .18f, 1});
    Triangle(fire, -4, -9, 7, -30, 12, -9, {.99f, .68f, .22f, 1});
    Triangle(fire, -3, -9, 1, -26, 5, -9, {1.f, .88f, .48f, 1});
    LoadDirectionalPack(L"runtime\\subway_boss.bin", 3, m_ConductorModels);
    constexpr std::array<const wchar_t*, 4> cloudPacks{
        L"runtime\\ObsidianGolem_Boss.bin", L"runtime\\CrystalBeetle.bin",
        L"runtime\\ShadowHound.bin", L"runtime\\RuneWisp.bin"};
    for (size_t i = 0; i < cloudPacks.size(); ++i)
    {
        LoadDirectionalPack(cloudPacks[i], 12, m_CloudMonsters[i]);
    }
    constexpr std::array<const wchar_t*, 4> parkMonsters{
        L"runtime\\NightmareCarousel_Boss.bin", L"runtime\\BalloonImp.bin",
        L"runtime\\TicketMimic.bin", L"runtime\\ClockworkPuppet.bin"};
    for (size_t i = 0; i < parkMonsters.size(); ++i)
    {
        LoadDirectionalPack(parkMonsters[i], 12, m_ParkMonsters[i]);
    }
    constexpr std::array<const wchar_t*, 7> parkPacks{
        L"runtime\\Park_Entrance.bin", L"runtime\\Park_TicketBooth.bin",
        L"runtime\\Park_FerrisWheel.bin", L"runtime\\Park_TeaCups.bin",
        L"runtime\\Park_PopcornCart.bin", L"runtime\\Park_Bench.bin",
        L"runtime\\Park_Lamp.bin"};
    for (size_t i = 0; i < parkPacks.size(); ++i)
    {
        LoadDirectionalPack(parkPacks[i], i == 2 || i == 3 ? 16 : 1, m_ParkProps[i]);
    }
    m_Initialized = true;
}

const std::vector<Renderer::ModelVertex>& PrimitiveModels::GetFacing(ModelId id, float x,
                                                                     float y) const
{
    const int value = static_cast<int>(id);
    if (loadedFromResource && id == ModelId::Lumi)
    {
        const auto& mesh = m_FacingModels[LumiFacingPose][CharacterVisual::FacingSector(x, y)];
        return mesh.empty() ? Get(id) : mesh;
    }
    if (loadedFromResource && (id == ModelId::SchoolGuard || id == ModelId::StoreClerk))
    {
        const ModelId base = id == ModelId::SchoolGuard ? ModelId::Security_GuardView0
                                                        : ModelId::Convenience_ClerkView0;
        return Get(static_cast<ModelId>(int(base) + CharacterVisual::FacingSector(x, y)));
    }
    if (loadedFromResource && value >= int(ModelId::Villager_01View0) &&
        value <= int(ModelId::Convenience_ClerkView7))
    {
        const int base = value - (value - int(ModelId::Villager_01View0)) % 8;
        return Get(static_cast<ModelId>(base + CharacterVisual::FacingSector(x, y)));
    }
    const ModelId characters[] = {ModelId::Yuna, ModelId::Jisoo, ModelId::SchoolGuard,
                                  ModelId::StoreClerk};
    for (int i = 0; i < 4; ++i)
    {
        if (loadedFromResource && id == characters[i])
        {
            return Get(static_cast<ModelId>(int(ModelId::YunaFacing0) + i * 8 +
                                            CharacterVisual::FacingSector(x, y)));
        }
    }
    const int student = static_cast<int>(ModelId::StudentIdle);
    const int pose = value < 6                                 ? value
                     : value >= student && value < student + 5 ? 6 + value - student
                                                               : -1;
    if (loadedFromResource && pose >= 0)
    {
        return m_FacingModels[pose][CharacterVisual::FacingSector(x, y)];
    }
    return Get(id);
}

const std::vector<Renderer::ModelVertex>& PrimitiveModels::GetParkBoss(float x, float y,
                                                                      bool attacking) const
{
    const auto& mesh = m_FacingModels[ParkBossFacingPose + (attacking ? 1 : 0)]
                                    [CharacterVisual::FacingSector(x, y)];
    return mesh.empty() ? Get(ModelId::Shade0) : mesh;
}

const std::vector<Renderer::ModelVertex>& PrimitiveModels::GetConductorBoss(float x, float y,
                                                                            int pose) const
{
    const int view = CharacterVisual::FacingSector(x, y);
    const auto& mesh = m_ConductorModels[(std::max)(0, (std::min)(2, pose))][view];
    return mesh.empty() ? GetFacing(ModelId::ShadowEater, x, y) : mesh;
}

const std::vector<Renderer::ModelVertex>& PrimitiveModels::GetCloudMonster(
    int kind, size_t frame, float x, float y) const
{
    if (kind < 0 || static_cast<size_t>(kind) >= m_CloudMonsters.size() ||
        frame >= m_CloudMonsters[kind].size())
    {
        static const Mesh empty;
        return empty;
    }
    return m_CloudMonsters[kind][frame][CharacterVisual::FacingSector(x, y)];
}

const std::vector<Renderer::ModelVertex>& PrimitiveModels::GetParkProp(
    int kind, float x, float y, size_t frame) const
{
    static const Mesh empty;
    if (kind < 0 || static_cast<size_t>(kind) >= m_ParkProps.size() ||
        m_ParkProps[kind].empty())
    {
        return empty;
    }
    return m_ParkProps[kind][frame % m_ParkProps[kind].size()]
                      [CharacterVisual::FacingSector(x, y)];
}

const std::vector<Renderer::ModelVertex>& PrimitiveModels::GetParkMonster(
    int kind, size_t frame, float x, float y) const
{
    static const Mesh empty;
    if (kind < 0 || static_cast<size_t>(kind) >= m_ParkMonsters.size() ||
        frame >= m_ParkMonsters[kind].size())
    {
        return empty;
    }
    return m_ParkMonsters[kind][frame][CharacterVisual::FacingSector(x, y)];
}

bool PrimitiveModels::LoadDirectionalPack(const wchar_t* resource, size_t frames,
                                          DirectionalPack& output)
{
    Performance::Scope scope("cpu.assets.directional_pack_load_ms");
    const auto path = RuntimeFiles::ResourcePath(resource);
    if (path.empty())
    {
        return false;
    }
    std::ifstream file(path.c_str(), std::ios::binary | std::ios::ate);
    const auto length = file.tellg();
    if (!file || length < 24 || length > 32 * 1024 * 1024)
    {
        return false;
    }
    std::vector<unsigned char> bytes(static_cast<size_t>(length));
    file.seekg(0);
    file.read(reinterpret_cast<char*>(bytes.data()), bytes.size());
    std::uint32_t expected = 0;
    std::memcpy(&expected, bytes.data() + bytes.size() - 4, 4);
    std::uint32_t count = 0, directions = 0;
    std::memcpy(&count, bytes.data() + 8, 4);
    std::memcpy(&directions, bytes.data() + 12, 4);
    if (!file || std::memcmp(bytes.data(), "MGSBOSS1", 8) != 0 || count != frames * 8 ||
        directions != 8 || Hash(2166136261u, bytes.data(), bytes.size() - 4) != expected)
    {
        return false;
    }
    DirectionalPack candidate(frames);
    size_t offset = 16;
    for (auto& pose : candidate)
    {
        for (auto& mesh : pose)
        {
            if (offset + 4 > bytes.size() - 4)
            {
                return false;
            }
            std::uint32_t vertices = 0;
            std::memcpy(&vertices, bytes.data() + offset, 4);
            offset += 4;
            if (vertices == 0 || vertices > 60000 || vertices % 3 != 0 ||
                offset + vertices * sizeof(Renderer::ModelVertex) > bytes.size() - 4)
            {
                return false;
            }
            mesh.resize(vertices);
            std::memcpy(mesh.data(), bytes.data() + offset,
                        vertices * sizeof(Renderer::ModelVertex));
            offset += vertices * sizeof(Renderer::ModelVertex);
            for (const auto& vertex : mesh)
            {
                if (!std::isfinite(vertex.x) || !std::isfinite(vertex.y) ||
                    !std::isfinite(vertex.r) || !std::isfinite(vertex.g) ||
                    !std::isfinite(vertex.b) || !std::isfinite(vertex.a) ||
                    std::abs(vertex.x) > 2048 || std::abs(vertex.y) > 2048 ||
                    vertex.r < 0 || vertex.r > 1 || vertex.g < 0 || vertex.g > 1 ||
                    vertex.b < 0 || vertex.b > 1 || vertex.a < 0 || vertex.a > 1)
                {
                    return false;
                }
            }
        }
    }
    if (offset != bytes.size() - 4)
    {
        return false;
    }
    output = std::move(candidate);
    Performance::Profiler::Get().Gauge("assets.directional_pack_bytes", double(bytes.size()));
    return true;
}

const std::vector<Renderer::ModelVertex>& PrimitiveModels::GetYunaWalk(float elapsed) const
{
    const auto& mesh = m_FacingModels[YunaWalkPose][static_cast<size_t>(elapsed * 7.5f) % 8];
    return mesh.empty() ? GetFacing(ModelId::Yuna, -1.f, 0.f) : mesh;
}

bool PrimitiveModels::LoadResource()
{
    Performance::Scope scope("cpu.assets.resource_mesh_load_ms");
    const auto path = RuntimeFiles::ResourcePath(L"runtime\\school_models.bin");
    if (path.empty())
    {
        return false;
    }
    std::ifstream file(path.c_str(), std::ios::binary | std::ios::ate);
    const auto length = file.tellg();
    if (!file || length < 368 || length > 128 * 1024 * 1024)
    {
        return false;
    }
    std::vector<unsigned char> bytes(static_cast<size_t>(length));
    file.seekg(0);
    file.read(reinterpret_cast<char*>(bytes.data()), bytes.size());
    std::uint32_t expected = 0;
    std::memcpy(&expected, bytes.data() + bytes.size() - 4, 4);
    if (!file || std::memcmp(bytes.data(), "MGSRES03", 8) != 0 ||
        Hash(2166136261u, bytes.data(), bytes.size() - 4) != expected)
    {
        return false;
    }
    std::array<std::uint32_t, 3> counts{};
    std::memcpy(counts.data(), bytes.data() + 8, sizeof(counts));
    if (counts[0] != m_Models.size() ||
        (counts[1] != LumiFacingPose && counts[1] != ParkBossFacingPose &&
         counts[1] != YunaWalkPose && counts[1] != m_FacingModels.size()) || counts[2] != 8)
    {
        return false;
    }
    std::array<float, 32> sockets{};
    std::memcpy(sockets.data(), bytes.data() + 20, sizeof(sockets));
    for (float value : sockets)
    {
        if (!std::isfinite(value) || std::abs(value) > 300)
        {
            return false;
        }
    }
    static_assert(sizeof(BuildingVisuals::Style) == 6 * sizeof(float), "Resource layout mismatch");
    std::array<BuildingVisuals::Style, 9> buildingStyles{};
    std::memcpy(buildingStyles.data(), bytes.data() + 148, sizeof(buildingStyles));
    for (const auto& style : buildingStyles)
    {
        if (!std::isfinite(style.halfWidth) || style.halfWidth < .1f || style.halfWidth > 32 ||
            !std::isfinite(style.halfDepth) || style.halfDepth < .1f || style.halfDepth > 32 ||
            !std::isfinite(style.entranceX) || std::abs(style.entranceX) > 32 ||
            !std::isfinite(style.entranceY) || style.entranceY <= style.halfDepth ||
            style.entranceY > 32 || !std::isfinite(style.labelHeight) || style.labelHeight < 1 ||
            style.labelHeight > 1024 || !std::isfinite(style.shadowRadius) ||
            style.shadowRadius < 1 || style.shadowRadius > 1024)
        {
            return false;
        }
    }
    decltype(m_Models) candidate;
    decltype(m_FacingModels) facingCandidate;
    size_t offset = 364;
    auto readMesh = [&](Mesh& mesh)
    {
        if (offset + 4 > bytes.size() - 4)
        {
            return false;
        }
        std::uint32_t count = 0;
        std::memcpy(&count, bytes.data() + offset, 4);
        offset += 4;
        if (count == 0 || count > 60000 || count % 3 != 0 ||
            offset + count * sizeof(Renderer::ModelVertex) > bytes.size() - 4)
        {
            return false;
        }
        mesh.resize(count);
        std::memcpy(mesh.data(), bytes.data() + offset, count * sizeof(Renderer::ModelVertex));
        offset += count * sizeof(Renderer::ModelVertex);
        for (const auto& vertex : mesh)
        {
            if (!std::isfinite(vertex.x) || !std::isfinite(vertex.y) || std::abs(vertex.x) > 2048 ||
                std::abs(vertex.y) > 2048 || !std::isfinite(vertex.r) || !std::isfinite(vertex.g) ||
                !std::isfinite(vertex.b) || !std::isfinite(vertex.a) || vertex.r < 0 ||
                vertex.r > 1 || vertex.g < 0 || vertex.g > 1 || vertex.b < 0 || vertex.b > 1 ||
                vertex.a < 0 || vertex.a > 1)
            {
                return false;
            }
        }
        return true;
    };
    for (auto& mesh : candidate)
    {
        if (!readMesh(mesh))
        {
            return false;
        }
    }
    for (size_t i = 0; i < counts[1]; ++i)
    {
        for (auto& mesh : facingCandidate[i])
        {
            if (!readMesh(mesh))
            {
                return false;
            }
        }
    }
    if (offset != bytes.size() - 4)
    {
        return false;
    }
    m_Models = std::move(candidate);
    m_FacingModels = std::move(facingCandidate);
    CharacterVisual::SetDirectionSockets(sockets);
    BuildingVisuals::Set(buildingStyles);
    Performance::Profiler::Get().Gauge("assets.resource_mesh_count",
                                        double(m_Models.size() + counts[1] * counts[2]));
    Performance::Profiler::Get().Gauge("assets.resource_pack_bytes", double(bytes.size()));
    return true;
}

bool PrimitiveModels::Load()
{
    Performance::Scope scope("cpu.assets.model_disk_load_ms");
    const auto path = RuntimeFiles::Path(L"primitive_models_v8.bin");
    if (path.empty())
    {
        return false;
    }
    std::ifstream file(path.c_str(), std::ios::binary);
    char magic[8] = {};
    file.read(magic, sizeof(magic));
    if (!file || std::memcmp(magic, "EWMDL008", 8) != 0)
    {
        return false;
    }

    decltype(m_Models) candidate;
    std::uint32_t hash = 2166136261u;
    for (auto& mesh : candidate)
    {
        std::uint32_t count = 0;
        file.read(reinterpret_cast<char*>(&count), sizeof(count));
        if (!file || count == 0 || count > 20000 || count % 3 != 0)
        {
            return false;
        }
        mesh.resize(count);
        file.read(reinterpret_cast<char*>(mesh.data()), count * sizeof(mesh[0]));
        if (!file)
        {
            return false;
        }
        for (const auto& v : mesh)
        {
            if (!std::isfinite(v.x) || !std::isfinite(v.y) || std::abs(v.x) > 300 ||
                std::abs(v.y) > 300 || !std::isfinite(v.r) || !std::isfinite(v.g) ||
                !std::isfinite(v.b) || !std::isfinite(v.a) || v.r < 0 || v.r > 1 || v.g < 0 ||
                v.g > 1 || v.b < 0 || v.b > 1 || v.a < 0 || v.a > 1)
            {
                return false;
            }
        }
        hash = Hash(hash, &count, sizeof(count));
        hash = Hash(hash, mesh.data(), mesh.size() * sizeof(mesh[0]));
    }
    std::uint32_t storedHash = 0;
    file.read(reinterpret_cast<char*>(&storedHash), sizeof(storedHash));
    if (!file || storedHash != hash || file.peek() != std::ifstream::traits_type::eof())
    {
        return false;
    }
    m_Models = std::move(candidate);
    return true;
}

bool PrimitiveModels::Save() const
{
    Performance::Scope scope("cpu.assets.model_disk_save_ms");
    const auto path = RuntimeFiles::Path(L"primitive_models_v8.bin");
    if (path.empty())
    {
        return false;
    }
    const auto temporary = path + L".tmp";
    {
        std::ofstream file(temporary.c_str(), std::ios::binary | std::ios::trunc);
        file.write("EWMDL008", 8);
        std::uint32_t hash = 2166136261u;
        for (const auto& mesh : m_Models)
        {
            std::uint32_t count = static_cast<std::uint32_t>(mesh.size());
            file.write(reinterpret_cast<const char*>(&count), sizeof(count));
            file.write(reinterpret_cast<const char*>(mesh.data()), mesh.size() * sizeof(mesh[0]));
            hash = Hash(hash, &count, sizeof(count));
            hash = Hash(hash, mesh.data(), mesh.size() * sizeof(mesh[0]));
        }
        file.write(reinterpret_cast<const char*>(&hash), sizeof(hash));
        file.flush();
        if (!file)
        {
            return false;
        }
    }
    return RuntimeFiles::Commit(temporary, path);
}

void PrimitiveModels::Generate()
{
    Performance::Scope scope("cpu.assets.model_generate_ms");
    const Color robe = {.96f, .32f, .62f, 1}, dark = {.27f, .20f, .45f, 1};
    const Color gold = {1, .86f, .48f, 1}, skin = {1, .81f, .73f, 1};
    const Color white = {1, .95f, .98f, 1};
    const Color hair = {.57f, .32f, .68f, 1};
    // Distinct silhouettes, not just recolors: ponytail, bob/glasses, cap, apron.
    for (int person = 0; person < 4; ++person)
    {
        auto& mesh = m_Models[static_cast<int>(ModelId::Yuna) + person];
        const float body = person == 2 ? 15.f : 10.f;
        const float top = person == 2 ? -43.f : -37.f;
        const Color clothes = person == 0   ? Color{.90f, .57f, .62f, 1}
                              : person == 1 ? Color{.36f, .62f, .58f, 1}
                              : person == 2 ? Color{.24f, .35f, .55f, 1}
                                            : Color{.95f, .73f, .30f, 1};
        const Color head = person == 0   ? Color{.68f, .33f, .18f, 1}
                           : person == 1 ? Color{.16f, .22f, .25f, 1}
                                         : Color{.40f, .32f, .27f, 1};
        if (person == 0)
        {
            Ellipse(mesh, 14, -40, 7, 20, head);
        }
        Rect(mesh, -9, -18, 7, 18, dark);
        Rect(mesh, 3, -18, 7, 18, dark);
        Ellipse(mesh, -7, -1, 6, 3, dark);
        Ellipse(mesh, 7, -1, 6, 3, dark);
        Rect(mesh, -body, top, body * 2, -top - 15, clothes);
        Rect(mesh, -body - 5, top + 4, 5, 20, clothes);
        Rect(mesh, body, top + 4, 5, 20, clothes);
        Ellipse(mesh, -body - 2, top + 26, 3, 4, skin);
        Ellipse(mesh, body + 2, top + 26, 3, 4, skin);
        Ellipse(mesh, 0, top - 10, 12, 14, head);
        Ellipse(mesh, 0, top - 8, 10, 11, skin);
        Ellipse(mesh, 0, top - 19, 12, 6, head);
        Ellipse(mesh, -4, top - 9, 1.5f, 2, dark);
        Ellipse(mesh, 4, top - 9, 1.5f, 2, dark);
        if (person == 0)
        {
            Triangle(mesh, 9, top - 18, 19, top - 25, 19, top - 12, robe);
            Triangle(mesh, -10, -21, 10, -21, 15, -11, clothes);
            Triangle(mesh, -10, -21, 15, -11, -15, -11, clothes);
        }
        else if (person == 1)
        {
            Rect(mesh, -13, top - 17, 4, 18, head);
            Rect(mesh, 9, top - 17, 4, 18, head);
            Rect(mesh, -9, top - 12, 18, 2, gold);
            Rect(mesh, -9, top - 12, 2, 8, gold);
            Rect(mesh, 7, top - 12, 2, 8, gold);
            Rect(mesh, -9, top - 5, 18, 1, gold);
            Rect(mesh, 8, -30, 7, 16, {.30f, .20f, .38f, 1});
        }
        else if (person == 2)
        {
            Rect(mesh, -14, top - 28, 28, 10, clothes);
            Rect(mesh, -15, top - 19, 33, 4, dark);
            Star(mesh, 0, top - 24, 4, gold);
            Rect(mesh, -body, -19, body * 2, 4, dark);
            Rect(mesh, -2, -19, 5, 4, gold);
        }
        else
        {
            Rect(mesh, -8, top + 6, 16, 23, {.33f, .57f, .43f, 1});
            Rect(mesh, -6, top + 12, 5, 4, white);
            Rect(mesh, -3, top - 1, 6, 5, head);
        }
    }
    auto& fallen = m_Models[static_cast<int>(ModelId::YunaFallen)];
    fallen = m_Models[static_cast<int>(ModelId::Yuna)];
    for (auto& vertex : fallen)
    {
        const float x = vertex.x;
        vertex.x = -vertex.y * .85f - 24;
        vertex.y = x * .65f - 5;
    }
    auto& lumi = m_Models[static_cast<int>(ModelId::Lumi)];
    Ellipse(lumi, -15, -23, 13, 6, {.72f, .90f, 1, .8f});
    Ellipse(lumi, 15, -23, 13, 6, {.72f, .90f, 1, .8f});
    Ellipse(lumi, 0, -18, 12, 15, white);
    Triangle(lumi, -11, -26, -13, -47, -2, -30, white);
    Triangle(lumi, 2, -30, 13, -47, 11, -26, white);
    Ellipse(lumi, -4, -23, 2, 3, hair);
    Ellipse(lumi, 4, -23, 2, 3, hair);
    Star(lumi, 0, -12, 6, gold);
    auto& fragment = m_Models[static_cast<int>(ModelId::BlackFragment)];
    Rect(fragment, -4, -29, 8, 4, {.56f, .37f, .67f, 1});
    Rect(fragment, -2, -25, 4, 8, {.29f, .18f, .39f, 1});
    Triangle(fragment, 0, -19, -11, -2, 11, -2, {.61f, .42f, .74f, 1});
    Triangle(fragment, 0, -16, -8, -4, 8, -4, {.12f, .08f, .19f, 1});
    Triangle(fragment, -2, -14, -7, -5, -3, -5, {.53f, .32f, .69f, 1});
    Rect(fragment, -11, -2, 22, 3, {.33f, .20f, .45f, 1});
    auto& bag = m_Models[static_cast<int>(ModelId::YunaBag)];
    Ellipse(bag, 0, -22, 8, 6, dark);
    Rect(bag, -13, -23, 26, 23, {.70f, .37f, .30f, 1});
    Rect(bag, -10, -15, 20, 12, {.86f, .54f, .42f, 1});
    Star(bag, 6, -17, 6, robe);
    auto& eater = m_Models[static_cast<int>(ModelId::ShadowEater)];
    Ellipse(eater, 0, -28, 33, 30, {.13f, .08f, .22f, 1});
    Triangle(eater, -25, -40, -29, -84, -8, -51, hair);
    Triangle(eater, 8, -51, 29, -84, 25, -40, hair);
    Ellipse(eater, -12, -38, 7, 4, {.99f, .25f, .39f, 1});
    Ellipse(eater, 12, -38, 7, 4, {.99f, .25f, .39f, 1});
    for (int i = 0; i < 5; ++i)
    {
        Triangle(eater, -15.f + i * 6, -23, -9.f + i * 6, -23, -12.f + i * 6, -15, white);
    }
    for (int side : {-1, 1})
    {
        Ellipse(eater, side * 33.f, -14, 12, 10, dark);
        for (int claw = 0; claw < 3; ++claw)
        {
            Triangle(eater, side * (27.f + claw * 6), -10, side * (32.f + claw * 6), -10,
                     side * (34.f + claw * 6), 5, hair);
        }
    }
    // Normal student: no wand, transformation costume or combat pose.
    for (int frame = 0; frame < 5; ++frame)
    {
        auto& mesh = m_Models[static_cast<int>(ModelId::StudentIdle) + frame];
        const float step = frame ? std::sin((frame - 1) * 1.570796f) * 4 : 0;
        Ellipse(mesh, 0, -43, 13, 20, dark);
        Rect(mesh, -14, -32, 27, 22, {.42f, .28f, .23f, 1});
        Rect(mesh, -8 + step, -15, 5, 13, skin);
        Rect(mesh, 3 - step, -15, 5, 13, skin);
        Rect(mesh, -8 + step, -7, 5, 6, white);
        Rect(mesh, 3 - step, -7, 5, 6, white);
        Ellipse(mesh, -6 + step, -1, 5, 3, dark);
        Ellipse(mesh, 5 - step, -1, 5, 3, dark);
        Rect(mesh, -9, -37, 18, 16, white);
        Triangle(mesh, -9, -24, 9, -24, 14, -12, dark);
        Triangle(mesh, -9, -24, 14, -12, -14, -12, dark);
        for (int pleat = -9; pleat < 12; pleat += 5)
        {
            Rect(mesh, float(pleat), -21, 1, 8, {.46f, .45f, .65f, 1});
        }
        Triangle(mesh, -9, -37, 0, -28, 9, -37, dark);
        Triangle(mesh, -5, -31, 5, -31, 0, -24, {.76f, .27f, .37f, 1});
        Rect(mesh, -14, -33 + step * .4f, 5, 14, white);
        Rect(mesh, 9, -33 - step * .4f, 5, 14, white);
        Ellipse(mesh, -11, -18 + step * .4f, 3, 4, skin);
        Ellipse(mesh, 11, -18 - step * .4f, 3, 4, skin);
        Ellipse(mesh, 0, -47, 10, 12, skin);
        Ellipse(mesh, 0, -57, 12, 7, dark);
        Triangle(mesh, -11, -57, 3, -57, -7, -46, dark);
        Ellipse(mesh, -4, -47, 1.5f, 2, dark);
        Ellipse(mesh, 4, -47, 1.5f, 2, dark);
        Rect(mesh, -2, -41, 4, 1, {.78f, .43f, .44f, 1});
        Rect(mesh, 7, -55, 6, 2, {.95f, .67f, .38f, 1});
    }
    for (int frame = 0; frame < 6; ++frame)
    {
        auto& mesh = m_Models[frame];
        float step = frame >= 1 && frame <= 4 ? std::sin((frame - 1) * 1.570796f) * 4 : 0;
        float hand = frame == 5 ? CharacterVisual::CastHandY : CharacterVisual::IdleHandY;
        // Twin tails, pleated skirt, ribbons and boots share all six cached poses.
        Ellipse(mesh, -13 - step * .3f, -38, 6, 18, hair);
        Ellipse(mesh, 13 + step * .3f, -38, 6, 18, hair);
        Ellipse(mesh, -14 - step * .3f, -41, 2, 12, {.78f, .51f, .83f, 1});
        Ellipse(mesh, 12 + step * .3f, -41, 2, 12, {.78f, .51f, .83f, 1});
        Rect(mesh, -8 + step, -14, 6, 14, white);
        Rect(mesh, 3 - step, -14, 6, 14, white);
        Rect(mesh, -8 + step, -8, 6, 2, robe);
        Rect(mesh, 3 - step, -8, 6, 2, robe);
        Ellipse(mesh, -6 + step, -2, 4, 2, dark);
        Ellipse(mesh, 6 - step, -2, 4, 2, dark);
        Triangle(mesh, -9, -38, 9, -38, 14, -10, robe);
        Triangle(mesh, -9, -38, 14, -10, -13, -10, robe);
        Rect(mesh, -8, -38, 16, 15, white);
        Triangle(mesh, -8, -24, -13, -10, -2, -10, {.73f, .23f, .53f, 1});
        for (int pleat = -6; pleat <= 6; pleat += 4)
        {
            Triangle(mesh, float(pleat), -24, float(pleat + 1), -11, float(pleat + 4), -11,
                     {1, .54f, .74f, 1});
        }
        Rect(mesh, -13, -12, 27, 3, white);
        for (int lace = -11; lace <= 11; lace += 4)
        {
            Ellipse(mesh, float(lace), -10, 2, 1.5f, white);
        }
        Triangle(mesh, -8, -38, 0, -30, -2, -38, {.67f, .66f, .86f, 1});
        Triangle(mesh, 8, -38, 0, -30, 2, -38, {.67f, .66f, .86f, 1});
        Rect(mesh, -8, -24, 16, 2, gold);
        Triangle(mesh, 0, -33, -9, -38, -9, -29, robe);
        Triangle(mesh, 0, -33, 9, -38, 9, -29, robe);
        Ellipse(mesh, 0, -33, 3, 3, gold);
        Rect(mesh, 9, hand, 10, 6, white);
        Rect(mesh, 14, hand, 2, 6, robe);
        Ellipse(mesh, -11, -32, 4, 5, white);
        Rect(mesh, -14, -29, 5, 8, skin);
        Rect(mesh, -14, -23, 5, 4, white);
        Ellipse(mesh, 18, hand + 3, 3, 3, skin);
        Ellipse(mesh, 0, -45, 8, 10, skin);
        Ellipse(mesh, 0, -53, 9, 5, hair);
        Ellipse(mesh, -3, -55, 5, 1.5f, {.83f, .60f, .88f, 1});
        Triangle(mesh, -9, -53, -2, -53, -7, -44, hair);
        Rect(mesh, -5, -46, 3, 4, dark);
        Rect(mesh, 3, -46, 3, 4, dark);
        Rect(mesh, -5, -46, 1, 1, white);
        Rect(mesh, 3, -46, 1, 1, white);
        Ellipse(mesh, -6, -41, 2, 1, {1, .57f, .66f, .7f});
        Ellipse(mesh, 6, -41, 2, 1, {1, .57f, .66f, .7f});
        Rect(mesh, -1, -39, 2, 1, {.66f, .33f, .44f, 1});
        Triangle(mesh, -12, -52, -20, -59, -20, -48, robe);
        Triangle(mesh, 12, -52, 20, -59, 20, -48, robe);
        Rect(mesh, 19, hand - 22, 3, 40, white);
        Rect(mesh, 19, hand - 4, 3, 4, robe);
        float tipY = hand + CharacterVisual::WandHeadOffset;
        Star(mesh, CharacterVisual::WandX, tipY, 11, {.66f, .40f, .24f, 1});
        Star(mesh, CharacterVisual::WandX, tipY, 9, gold);
        Ellipse(mesh, CharacterVisual::WandX, tipY, 3, 3, robe);
        Ellipse(mesh, CharacterVisual::WandX - 1, tipY - 1, 1, 1, white);
        Triangle(mesh, 19, hand - 15, 12, hand - 9, 17, hand - 3, robe);
        Triangle(mesh, 22, hand - 15, 29, hand - 10, 24, hand - 2, robe);
    }

    for (int kind = 0; kind < 2; ++kind)
    {
        for (int frame = 0; frame < 4; ++frame)
        {
            auto& mesh = m_Models[static_cast<int>(ModelId::Slime0) + kind * 4 + frame];
            float bob = std::sin(frame * 1.570796f) * 2;
            if (kind == 0)
            {
                Ellipse(mesh, 0, -13 + bob, 18 + bob, 14 - bob, {.48f, .39f, .72f, 1});
                Ellipse(mesh, -6, -20 + bob, 6, 3, {.86f, .68f, .94f, .7f});
            }
            else
            {
                Triangle(mesh, -17, 0, 0, -43 + bob, 17, 0, {.40f, .31f, .48f, 1});
                Triangle(mesh, -13, -28, -17, -47 + bob, -1, -32, {.59f, .43f, .54f, 1});
                Ellipse(mesh, -9, -39 + bob, 5, 17, hair);
                Ellipse(mesh, 9, -39 + bob, 5, 17, hair);
                Ellipse(mesh, 0, -21 + bob, 15, 16, dark);
                Rect(mesh, -14, -4 + bob, 5, 5, dark);
                Rect(mesh, 9, -4 - bob, 5, 5, dark);
            }
            Rect(mesh, -9, -18 + bob, 5, 3, gold);
            Rect(mesh, 4, -18 + bob, 5, 3, gold);
        }
    }

    auto& tree = m_Models[static_cast<int>(ModelId::Tree)];
    Rect(tree, -4, -45, 8, 45, {.32f, .23f, .16f, 1});
    Triangle(tree, -9, 0, -2, -24, 0, 0, {.43f, .28f, .24f, 1});
    Triangle(tree, 0, 0, 3, -22, 12, 0, {.27f, .19f, .22f, 1});
    Rect(tree, -2, -40, 2, 34, {.57f, .37f, .30f, 1});
    Triangle(tree, -2, -28, -20, -49, -13, -28, {.35f, .23f, .22f, 1});
    Triangle(tree, 2, -30, 21, -58, 13, -31, {.40f, .27f, .23f, 1});
    for (int layer = 0; layer < 3; ++layer)
    {
        float w = 28.f - layer * 5;
        float y = -18.f - layer * 23;
        Ellipse(tree, 0, y - 15, w, 20, {.67f, .32f, .53f, 1});
        for (int cluster = 0; cluster < 5; ++cluster)
        {
            float angle = cluster * 1.256637f;
            float cx = std::cos(angle) * w * .60f;
            float cy = y - 17 + std::sin(angle) * 9;
            Ellipse(tree, cx, cy, 12, 11, {.88f, .49f + layer * .04f, .68f, 1});
            Ellipse(tree, cx - 3, cy - 4, 8, 6, {1, .73f, .83f, 1});
            Star(tree, cx - 4, cy - 5, 2.5f, {1, .91f, .89f, 1});
        }
    }
    for (int petal = 0; petal < 7; ++petal)
    {
        Ellipse(tree, -15.f + petal * 5, float(petal % 3), 2, 1, {.94f, .62f, .74f, .8f});
    }

    auto& rock = m_Models[static_cast<int>(ModelId::Rock)];
    Triangle(rock, -23, -3, -10, -26, 20, -3, {.37f, .42f, .45f, 1});
    Triangle(rock, -10, -26, 10, -24, 20, -3, {.52f, .55f, .53f, 1});
    Triangle(rock, -23, -3, -10, -26, -6, -12, {.47f, .50f, .58f, 1});
    Triangle(rock, -10, -26, 10, -24, -6, -12, {.68f, .68f, .73f, 1});
    Triangle(rock, -6, -12, 10, -24, 8, -4, {.53f, .53f, .64f, 1});
    Triangle(rock, 10, -24, 20, -3, 8, -4, {.30f, .33f, .43f, 1});
    Triangle(rock, -23, -3, -6, -12, 8, -4, {.36f, .38f, .47f, 1});
    Triangle(rock, -4, -21, -7, -14, -5, -8, {.27f, .30f, .38f, 1});
    Ellipse(rock, -14, -5, 6, 2, {.36f, .51f, .40f, 1});
    Ellipse(rock, 6, -4, 4, 1.5f, {.45f, .61f, .44f, 1});
    Ellipse(rock, -25, 0, 4, 2, {.54f, .54f, .63f, 1});
    Ellipse(rock, 23, 1, 3, 2, {.42f, .44f, .52f, 1});

    auto& shelter = m_Models[static_cast<int>(ModelId::Shelter)];
    // Modern school facade with flat roof, classroom windows and entrance clock.
    Rect(shelter, -49, -95, 98, 90, {.89f, .83f, .79f, 1});
    Rect(shelter, -53, -100, 106, 7, {.39f, .48f, .68f, 1});
    for (int y = -82; y < -20; y += 25)
    {
        for (int x = -41; x <= 31; x += 24)
        {
            Rect(shelter, float(x), float(y), 16, 17, {.40f, .68f, .84f, 1});
            Rect(shelter, float(x + 7), float(y), 2, 17, white);
            Rect(shelter, float(x), float(y + 16), 18, 2, {.57f, .55f, .65f, 1});
            Triangle(shelter, float(x + 1), float(y + 1), float(x + 6), float(y + 1), float(x + 1),
                     float(y + 10), {.79f, .90f, .96f, 1});
        }
    }
    Rect(shelter, -11, -28, 22, 23, dark);
    Rect(shelter, -16, -32, 32, 5, robe);
    Rect(shelter, -15, -5, 30, 3, {.70f, .68f, .74f, 1});
    Rect(shelter, -19, -2, 38, 3, {.57f, .56f, .66f, 1});
    Ellipse(shelter, 0, -109, 11, 11, white);
    Rect(shelter, -1, -117, 2, 8, dark);
    Rect(shelter, 0, -110, 6, 2, dark);

    const Color facades[] = {{.72f, .60f, .86f, 1}, {.92f, .64f, .70f, 1}, {.51f, .72f, .86f, 1},
                             {.93f, .81f, .52f, 1}, {.91f, .86f, .77f, 1}, {.60f, .82f, .68f, 1},
                             {.83f, .65f, .48f, 1}, {.86f, .94f, .93f, 1}, {.63f, .60f, .87f, 1}};
    for (int variant = 0; variant < 9; ++variant)
    {
        auto& building = m_Models[int(ModelId::VillageHouseLilac) + variant];
        const Color wall = facades[variant];
        const Color roof{wall.r * .6f, wall.g * .6f, wall.b * .6f, 1};
        const float height = variant == 4 ? 112.f : variant >= 6 ? 94.f : 65.f;
        Rect(building, -42, -height, 72, height, wall);
        Triangle(building, 30, -height, 48, -height - 10, 48, -10, roof);
        Triangle(building, 30, -height, 48, -10, 30, 0, roof);
        if (variant < 4)
        {
            Triangle(building, -49, -height, -7, -height - 37, 37, -height, roof);
            Triangle(building, -7, -height - 37, 48, -height - 20, 37, -height, wall);
            Rect(building, 15, -height - 35, 9, 20, roof);
        }
        else
        {
            Rect(building, -47, -height - 8, 82, 10, roof);
        }
        for (float y = -height + 14; y < -30; y += 28)
        {
            for (int x = -32; x < 22; x += 24)
            {
                Rect(building, float(x), y, 16, 19, {.29f, .49f, .67f, 1});
                Rect(building, float(x + 7), y, 2, 19, white);
                Rect(building, float(x), y + 18, 18, 2, white);
            }
        }
        Rect(building, -13, -29, 21, 29, {.22f, .27f, .36f, 1});
        Rect(building, -10, -25, 15, 19, {.55f, .77f, .85f, 1});
        Rect(building, 2, -13, 2, 3, gold);
        Rect(building, -19, 0, 34, 4, {.66f, .65f, .68f, 1});
        if (variant >= 4)
        {
            Rect(building, -39, -41, 65, 10, roof);
            if (variant == 7)
            {
                Rect(building, -8, -height - 1, 6, 20, {.9f, .3f, .4f, 1});
                Rect(building, -15, -height + 6, 20, 6, {.9f, .3f, .4f, 1});
            }
            if (variant == 4)
            {
                Ellipse(building, -7, -height + 9, 9, 9, white);
                Rect(building, -8, -height + 2, 2, 8, dark);
                Rect(building, -7, -height + 9, 5, 2, dark);
            }
        }
        else
        {
            Ellipse(building, -33, -3, 8, 5, {.33f, .59f, .39f, 1});
            Ellipse(building, -31, -7, 3, 3, robe);
        }
    }

    auto& fire = m_Models[static_cast<int>(ModelId::Campfire)];
    Ellipse(fire, 0, -1, 17, 8, {.35f, .35f, .35f, 1});
    Ellipse(fire, 0, -4, 13, 6, {.92f, .63f, .89f, 1});

    auto& coin = m_Models[static_cast<int>(ModelId::Coin)];
    Ellipse(coin, 0, -7, 7, 5, gold);
    Ellipse(coin, 0, -8, 3, 2, {.94f, .90f, .54f, 1});

    auto& potion = m_Models[static_cast<int>(ModelId::Potion)];
    Ellipse(potion, 0, -8, 7, 8, {.87f, .25f, .37f, 1});
    Rect(potion, -3, -20, 6, 6, {.65f, .45f, .24f, 1});
    Ellipse(potion, -3, -11, 2, 3, {1, .74f, .78f, .8f});

    auto& crystal = m_Models[static_cast<int>(ModelId::Crystal)];
    Triangle(crystal, -7, -8, 0, -22, 7, -8, {.30f, .95f, .83f, 1});
    Triangle(crystal, -7, -8, 7, -8, 0, -1, {.19f, .58f, .68f, 1});

    auto& shadow = m_Models[static_cast<int>(ModelId::Shadow)];
    for (int layer = 5; layer >= 1; --layer)
    {
        Ellipse(shadow, -6, 3, 12.f + layer * 2, 3.f + layer, {.01f, .02f, .04f, .04f});
    }
    // Emergency fallback only; production reads every model from the supplied resource pack.
    for (auto& mesh : m_Models)
    {
        if (mesh.empty())
        {
            mesh = m_Models[static_cast<int>(ModelId::Rock)];
        }
    }
}
} // namespace Hunting
