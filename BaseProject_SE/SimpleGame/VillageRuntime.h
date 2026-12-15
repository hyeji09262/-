#pragma once

// Included inside Tutorial after movement helpers; shared by training and story exploration.
struct VillageVisit
{
    Vec position{31, 26};
    Vec facing{.70710678f, -.70710678f};
    int health = 60;
    float magic = 30;
    int healthPotions = 5;
    int magicPotions = 5;
    int defeated = 0;
    float time = 0;
    std::array<int, 3> regionalKills{};
    std::vector<Monster> wildlife;
};

static std::array<VillageVisit, 2> visits;

inline void SyncWorldVitals(int previousMaxHealth, int previousMaxMana)
{
    const int healthIncrease = worldGrowth.stats.maxHealth - previousMaxHealth;
    const int manaIncrease = worldGrowth.stats.maxMana - previousMaxMana;
    int& currentHealth = exploration ? hp : visits[1].health;
    float& currentMana = exploration ? mana : visits[1].magic;
    if (currentHealth > 0)
    {
        currentHealth = (std::max)(0, (std::min)(worldGrowth.stats.maxHealth,
                                                currentHealth + healthIncrease));
    }
    currentMana = (std::max)(0.f, (std::min)(float(worldGrowth.stats.maxMana),
                                             currentMana + manaIncrease));
}

enum class MiaQuest
{
    MeetMia,
    ShowFragment,
    VisitPark,
    ParkIncident,
    ReportPark,
    Complete
};

static MiaQuest miaQuest = MiaQuest::MeetMia;
static bool chapterFiveComplete = false;
static bool chapterFiveReported = false;
static bool newTownTicket = false;
static bool miaQuestShortcut = false;
constexpr int StoryMall = 4;
constexpr int StoryPark = 6;
constexpr Vec MiaPosition{14, 2};
constexpr Vec MiaCounter{14, 5};
constexpr float MiaInteractionRange = 2.3f;
constexpr float BuildingEntryRange = 2.f;
constexpr float WorldStoryInteractionRange = 1.8f;
constexpr int ParkSceneRequest = 4;
constexpr int HuntingSceneRequest = 5;
constexpr int SubwaySceneRequest = 6;
constexpr int NewTownSceneRequest = 7;
constexpr int NewTownFare = 100;

inline void StoreVillagePotions()
{
    if (recoveryShop)
    {
        recoveryShop->potions = potions;
        recoveryShop->manaPotions = manaPotions;
    }
    else
    {
        QuestTwo::StoreWorldPotions(potions, manaPotions);
    }
}

static bool huntingShortcut = false;

inline bool HuntingEntranceOpen()
{
    return exploration && (huntingShortcut || QuestTwo::Finished());
}

inline bool MiaQuestUnlocked()
{
    return exploration && (miaQuestShortcut || QuestTwo::Finished() || chapterFiveComplete);
}

inline bool IsMia(const TownPopulation::Staff& staff, int town)
{
    return town == 0 && MiaQuestUnlocked() &&
           staff.model == Hunting::ModelId::Department_Staff_01View0;
}

inline int MiaQuestDestination()
{
    if (!MiaQuestUnlocked())
    {
        return -1;
    }
    if (miaQuest == MiaQuest::Complete)
    {
        return chapterFiveComplete ? (chapterFiveReported ? -1 : StoryMall) : 5;
    }
    return miaQuest == MiaQuest::VisitPark || miaQuest == MiaQuest::ParkIncident
               ? StoryPark
               : StoryMall;
}

inline const char* MiaQuestObjective()
{
    switch (miaQuest)
    {
    case MiaQuest::MeetMia:
        return "별빛 쇼핑몰 안내 데스크에서 미아를 만나세요.";
    case MiaQuest::ShowFragment:
        return "미아에게 검은 조각을 보여 주세요. [E]";
    case MiaQuest::VisitPark:
    case MiaQuest::ParkIncident:
        return "별빛 중앙공원에 들어가 검은 조각의 반응을 조사하세요.";
    case MiaQuest::ReportPark:
        return "별빛 쇼핑몰의 미아에게 공원에서 찾은 조각을 보여 주세요.";
    case MiaQuest::Complete:
        return chapterFiveComplete ? (chapterFiveReported
                                          ? newTownTicket
                                                ? "별빛역 안 역무원에게 구름 마을행 열차 탑승을 요청하세요."
                                                : "별빛역 안 역무원에게 구름 마을행 티켓을 구매하세요."
                                          : "별빛 쇼핑몰의 미아에게 큰 검은 조각을 보여 주세요.")
                                   : "별빛역 입구에서 [E]로 들어가 마지막 열차를 조사하세요.";
    }
    return "";
}

inline void TalkToMia()
{
    switch (miaQuest)
    {
    case MiaQuest::MeetMia:
        Say("미아: 루미가 보냈구나. 그 검은 조각, 잠깐 보여 줄래?");
        miaQuest = MiaQuest::ShowFragment;
        break;
    case MiaQuest::ShowFragment:
    {
        const int previousMaxHealth = worldGrowth.stats.maxHealth;
        const int previousMaxMana = worldGrowth.stats.maxMana;
        worldGrowth.Award(Rpg::MiaQuestExperience);
        SyncWorldVitals(previousMaxHealth, previousMaxMana);
        Say("미아: 별빛 중앙공원에서 같은 마력이 느껴졌어. · 경험치 +" +
            std::to_string(Rpg::MiaQuestExperience));
        miaQuest = MiaQuest::VisitPark;
        break;
    }
    case MiaQuest::VisitPark:
    case MiaQuest::ParkIncident:
        Say("미아: 중앙공원에 들어가 봐. 가까워지면 조각이 반응할 거야.");
        break;
    case MiaQuest::ReportPark:
        Say("미아: 두부를 구했구나! 이 조각에서도 같은 마력이 느껴져. 이번에는 별빛역 쪽이야.");
        miaQuest = MiaQuest::Complete;
        break;
    case MiaQuest::Complete:
        if (chapterFiveComplete)
        {
            chapterFiveReported = true;
            Say("미아: 큰 조각은 구름 마을 관측소와 연결되어 있어. "
                "별빛역 안 역무원에게 100골드 티켓을 사고 다시 [E]를 눌러 탑승해.");
        }
        else
        {
            Say("미아: 별빛역에서 같은 마력이 느껴져. 마지막 열차를 조사해 줘.");
        }
        break;
    }
}

inline int CurrentTown()
{
    return interior >= 0 ? CoastalWorld::Buildings()[interior].town
                         : CoastalWorld::NearestTown(player.y);
}

inline void LeaveBuilding()
{
    if (interior < 0)
    {
        return;
    }
    player = outdoorReturn;
    interior = -1;
    interiorRoom = 0;
    actions.height = actions.velocity = 0;
    spells.clear();
    particles.clear();
    std::fill(keys, keys + 256, false);
    scene.Clear();
}

inline void SetExploration(bool enabled, bool unlocked)
{
    if (enabled != exploration)
    {
        LeaveBuilding();
        auto& previous = visits[exploration ? 1 : 0];
        previous.position = player;
        previous.facing = facingDirection;
        previous.health = hp;
        previous.magic = mana;
        previous.healthPotions = potions;
        previous.magicPotions = manaPotions;
        previous.defeated = kills;
        previous.time = elapsed;
        previous.regionalKills = townKills;
        previous.wildlife = std::move(monsters);
        auto& next = visits[enabled ? 1 : 0];
        player = next.position;
        facingDirection = next.facing;
        castDirection = facingDirection;
        hp = next.health;
        mana = next.magic;
        potions = next.healthPotions;
        manaPotions = next.magicPotions;
        kills = next.defeated;
        elapsed = next.time;
        townKills = next.regionalKills;
        monsters = std::move(next.wildlife);
        spells.clear();
        particles.clear();
        actions = PlayerActions{};
        castPose = attackCD = hurtCD = 0;
        scene.Clear();
    }
    sceneRequest = 0;
    exploration = enabled;
    storyMagicUnlocked = unlocked;
    if (!MagicUnlocked())
    {
        monsters.clear();
    }
    paused = false;
    moving = false;
    std::fill(keys, keys + 256, false);
}

inline bool SchoolInteraction()
{
    const auto& room = SchoolLayout::Get(interiorRoom);
    if (Dist(player, {room.width * .5f, room.height - 1.5f}) < BuildingEntryRange)
    {
        if (interiorRoom == 0)
        {
            LeaveBuilding();
        }
        else
        {
            for (const auto& door : SchoolLayout::Doors())
            {
                if (door.room == interiorRoom)
                {
                    player = {door.x, door.y + 2};
                    break;
                }
            }
            interiorRoom = 0;
            scene.Clear();
            Say("중앙 복도로 돌아왔습니다.");
        }
        return true;
    }
    if (interiorRoom == 0)
    {
        for (const auto& door : SchoolLayout::Doors())
        {
            if (Dist(player, {door.x, door.y}) < 2.f)
            {
                interiorRoom = door.room;
                const auto& next = SchoolLayout::Get(interiorRoom);
                player = {next.width * .5f, next.height - 3.f};
                int targetRoom;
                float targetX, targetY;
                std::string targetLabel;
                if (exploration && CoastalWorld::Buildings()[interior].town == 0 &&
                    QuestTwo::SchoolObjective(interiorRoom, player.x, player.y, targetRoom, targetX,
                                              targetY, targetLabel) &&
                    targetRoom == interiorRoom)
                {
                    sceneRequest = 3;
                    return true;
                }
                scene.Clear();
                Say(std::string(next.name) + " · 출입문에서 E를 누르면 복도로 돌아갑니다.");
                Performance::Profiler::Get().Count("school.room_entries_count");
                return true;
            }
        }
    }
    else if (Dist(player, {room.width * .5f, 4}) < 2)
    {
        const char* details[] = {
            "",
            "체육관 대출 기록에 검은 가루가 묻어 있습니다.",
            "체육관의 노란 목표를 따라 사건을 조사하세요.",
            "방송 장비에서 체육관 쪽 발소리가 들립니다.",
            "1학년 1반 · 오늘의 시간표: 국어, 수학, 마법 사고 예방.",
            "1학년 2반 · 칠판에는 '학교를 구해도 숙제는 제출'이라고 적혀 있습니다.",
            "과학실 · 보라색 시약은 마나 물약이 아닙니다. 마시지 마세요.",
            "미술실 · 학생들이 그린 별빛 마을 풍경이 놓여 있습니다."};
        Say(details[interiorRoom]);
    }
    return true;
}

inline bool BuildingInteraction()
{
    if (actions.height > 0)
    {
        return false;
    }
    if (interior < 0)
    {
        if (HuntingEntranceOpen() && Dist(player, HuntingEntrance) < BuildingEntryRange)
        {
            sceneRequest = HuntingSceneRequest;
            return true;
        }
        for (size_t i = 0; i < CoastalWorld::Buildings().size(); ++i)
        {
            const auto& building = CoastalWorld::Buildings()[i];
            const Vec entrance{CoastalWorld::DoorX(building), CoastalWorld::DoorY(building)};
            if (Dist(player, entrance) < BuildingEntryRange)
            {
                if (building.interior == 5)
                {
                    if (int(i) == StoryPark && MiaQuestUnlocked() && miaQuest >= MiaQuest::VisitPark)
                    {
                        if (miaQuest == MiaQuest::VisitPark)
                        {
                            miaQuest = MiaQuest::ParkIncident;
                        }
                        sceneRequest = ParkSceneRequest;
                        return true;
                    }
                    Say("중앙공원 · 주민들의 쉼터입니다. 앞으로 이곳에서 마을 이야기가 이어집니다.");
                    return true;
                }
                if (int(i) == 5 && MiaQuestUnlocked() && miaQuest == MiaQuest::Complete)
                {
                    sceneRequest = SubwaySceneRequest;
                    return true;
                }
                outdoorReturn = {CoastalWorld::DoorX(building), CoastalWorld::DoorY(building)};
                interior = int(i);
                interiorRoom = 0;
                player = building.interior == 1 ? Vec{18, 10} : Vec{10, 15};
                spells.clear();
                particles.clear();
                scene.Clear();
                Say(std::string(building.name) + "에 들어왔습니다. 출입구 [E]로 나갈 수 있습니다.");
                int targetRoom;
                float targetX, targetY;
                std::string targetLabel;
                if (exploration && building.town == 0 && building.interior == 1 &&
                    QuestTwo::SchoolObjective(0, player.x, player.y, targetRoom, targetX, targetY,
                                              targetLabel) &&
                    targetRoom == 0)
                {
                    sceneRequest = 3;
                }
                Performance::Profiler::Get().Count("world.buildings_entered");
                return true;
            }
        }
        return false;
    }
    const auto& building = CoastalWorld::Buildings()[interior];
    if (building.interior == 6 && interior == 5 && chapterFiveComplete &&
        Dist(player, {5, 3}) < BuildingEntryRange)
    {
        if (!newTownTicket)
        {
            if (worldGrowth.coins < NewTownFare)
            {
                Say("새 마을행 티켓은 100골드입니다. 골드가 부족합니다.");
                return true;
            }
            worldGrowth.coins -= NewTownFare;
            newTownTicket = true;
            Say("새 마을행 티켓 구매 완료 · 발매기에서 [E]를 눌러 탑승하세요.");
            return true;
        }
        sceneRequest = NewTownSceneRequest;
        return true;
    }
    if (interior == StoryMall && MiaQuestUnlocked() &&
        (Dist(player, MiaCounter) < MiaInteractionRange || Dist(player, MiaPosition) < 1.8f))
    {
        TalkToMia();
        return true;
    }
    for (const auto& staff : TownPopulation::StaffMembers())
    {
        if (staff.kind == building.interior && staff.kind != 2 &&
            (staff.kind != 1 || staff.room == interiorRoom) &&
            Dist(player, {staff.x, staff.y}) < 1.8f)
        {
            Say(std::string(staff.name) + ": " + staff.line);
            return true;
        }
    }
    if (building.interior == 1)
    {
        return SchoolInteraction();
    }
    if (Dist(player, {VillageInterior::ExitX, VillageInterior::ExitY}) < BuildingEntryRange)
    {
        if (interiorRoom != 0)
        {
            interiorRoom = 0;
            player = {5, 6};
            scene.Clear();
            Say("학교 로비로 돌아왔습니다.");
        }
        else
        {
            LeaveBuilding();
        }
        return true;
    }
    if (building.interior == 0 && interior == 0 && exploration &&
        Dist(player, {VillageInterior::HomeTvX, VillageInterior::HomeTvY}) < 1.8f)
    {
        sceneRequest = 1;
        return true;
    }
    if (Dist(player, {14, VillageInterior::ServiceY(building.interior)}) < 2.3f)
    {
        if (building.interior == 2)
        {
            float x, y;
            int person;
            std::string objective;
            if (building.town == 0 && Prologue::WorldObjective(x, y, person, objective) &&
                person == 3)
            {
                Say(Prologue::InteractWorld());
                return true;
            }
            if (recoveryShop || QuestTwo::Finished())
            {
                shopOpen = true;
                Say("편의점 물약 판매 · 1: 체력 20골드 / 2: 마나 25골드 / E 또는 ESC: 닫기");
            }
            else
            {
                potions = (std::max)(5, potions);
                manaPotions = (std::max)(5, manaPotions);
                Say("초보자 보급: 체력/마나 물약을 각각 최소 5개까지 채웠습니다.");
            }
        }
        else if (building.interior == 4)
        {
            hp = exploration ? worldGrowth.stats.maxHealth : 5;
            mana = exploration ? float(worldGrowth.stats.maxMana) : 30.f;
            Say("병원에서 치료받았습니다. 체력과 마나가 회복됐습니다.");
        }
        else if (building.interior == 6)
        {
            Say("지하철 안내: 현재 악몽 안전 점검으로 운행 중단. 다음 지역 이야기에 연결될 장소입니다.");
        }
        else if (building.interior == 7)
        {
            Say("쇼핑몰 안내: 상점가와 분실물 센터입니다. 이곳의 의뢰는 추후 개방됩니다.");
        }
        else
        {
            Say(interiorRoom == 1
                    ? "도서관: 체육관 관련 기록에 검은 가루가 묻어 있습니다. 별빛 학교 로비에서 메인 퀘스트 2를 이어가세요."
                : interiorRoom == 2
                    ? "체육관: 훈련 도구와 코트가 놓여 있습니다. 사건 전투는 별빛 학교 로비에서 이어집니다."
                : interiorRoom == 3 ? "방송실: 녹음 장치에서 이상한 잡음이 들립니다."
                : building.interior == 3
                    ? "학원: 오늘 수업은 마법 사고 없이 귀가하는 방법입니다."
                    : "집 안에는 주민들의 일상과 소중한 물건들이 남아 있습니다.");
        }
    }
    return true;
}

inline void BuildSpawnSites()
{
    Performance::Scope scope("cpu.world.spawn_sites_build_ms");
    spawnSites.clear();
    for (int y = 3; y < MapHeight - 3; y += 3)
    {
        for (int x = 3; x < LandWidth - 3; x += 3)
        {
            Vec p{float(x), float(y)};
            if (Walkable(p) && !Safe(p) && !Path(x, y) && Dist(p, boss) > 5 && Dist(p, shrine) > 4)
            {
                spawnSites.push_back(p);
            }
        }
    }
    Performance::Profiler::Get().Gauge("world.spawn_sites_count", double(spawnSites.size()));
}

inline bool Respawn(Monster& monster, bool initial)
{
    Performance::Scope scope("cpu.world.respawn_search_ms");
    for (size_t attempt = 0; attempt < spawnSites.size(); ++attempt)
    {
        const Vec p = spawnSites[spawnCursor++ % spawnSites.size()];
        if ((exploration && p.y > 60) || Dist(p, player) < 10 ||
            (!initial && Dist(p, monster.p) < 10))
        {
            continue;
        }
        bool occupied = false;
        for (const auto& other : monsters)
        {
            if (&other != &monster && other.hp > 0 && Dist(p, other.p) < 2)
            {
                occupied = true;
                break;
            }
        }
        if (occupied)
        {
            continue;
        }
        monster.p = monster.home = p;
        monster.hp = 3;
        monster.cooldown = 1;
        monster.attackMotion = 0;
        monster.respawn = 0;
        Performance::Profiler::Get().Count("world.monsters_spawned");
        return true;
    }
    monster.respawn = .5f;
    Performance::Profiler::Get().Count("world.spawn_retries");
    return false;
}

inline void SyncWildlife()
{
    Performance::Scope scope("cpu.world.spawn_gate_ms");
    if (!MagicUnlocked())
    {
        monsters.clear();
        return;
    }
    if (monsters.empty() && interior < 0)
    {
        monsters.resize(CoastalWorld::WildPopulation);
        for (size_t i = 0; i < monsters.size(); ++i)
        {
            auto& monster = monsters[i];
            monster.hp = 0;
            monster.kind = int(i % MonsterAnimation::WildKinds);
            monster.phase = float(i) * .7f;
            spawnCursor = unsigned(i * spawnSites.size() / monsters.size());
            Respawn(monster, true);
        }
    }
}

inline WorldMonitor::Scene MonitorSnapshot()
{
    WorldMonitor::Scene snapshot;
    snapshot.id = exploration ? "world" : "tutorial";
    snapshot.name = exploration ? "별빛 마을 탐험" : "튜토리얼 · 별빛 마을";
    snapshot.paused = paused || (!exploration && (stage == 2 || stage == 5));
    snapshot.objective = MiaQuestDestination() >= 0 ? MiaQuestObjective()
                         : interior >= 0 ? CoastalWorld::Buildings()[interior].name
                         : exploration ? "별빛 마을 탐험 · 학교와 집에서 스토리 진행"
                                       : "튜토리얼 단계 " + std::to_string(stage);
    const int townCount = exploration ? 1 : CoastalWorld::TownCount;
    for (int i = 0; i < townCount * CoastalWorld::ResidentsPerTown; ++i)
    {
        const auto& npc = villagers[i];
        snapshot.npcs.push_back(
            {"resident_" + std::to_string(i), npc.name,
             interior < 0 && Dist(player, npc.p) < 1.8f ? "상호작용 근처" : "마을 생활 중", npc.p.x,
             npc.p.y, 0, true});
    }
    for (int town = 0; town < townCount; ++town)
    {
        for (size_t i = 0; i < TownPopulation::StaffMembers().size(); ++i)
        {
            const auto& staff = TownPopulation::StaffMembers()[i];
            float x = staff.x, y = staff.y + town * 70.f;
            if (staff.kind >= 0)
            {
                for (const auto& building : CoastalWorld::Buildings())
                {
                    if (building.town == town && building.interior == staff.kind)
                    {
                        x = building.x;
                        y = building.y;
                        break;
                    }
                }
            }
            snapshot.npcs.push_back(
                {"staff_" + std::to_string(town) + "_" + std::to_string(i),
                 IsMia(staff, town) ? "미아" : staff.name,
                 staff.kind < 0 ? "학교 정문 근무" : "시설 내부 근무", x, y, 0, true});
        }
        int threats = 0;
        for (const auto& monster : monsters)
        {
            if (monster.hp > 0 && CoastalWorld::NearestTown(monster.p.y) == town)
            {
                ++threats;
            }
        }
        WorldMonitor::Town state;
        state.id = "coast_town_" + std::to_string(town);
        state.name = CoastalWorld::TownName(town);
        state.population =
            CoastalWorld::ResidentsPerTown + int(TownPopulation::StaffMembers().size());
        state.threats = threats;
        state.defeated = townKills[town];
        state.safety = (std::max)(0, 100 - threats * 4);
        state.atmosphere = !MagicUnlocked()     ? "평온 · 변신 전 악몽 미출현"
                           : state.safety >= 60 ? "경계 · 외곽 순찰 필요"
                                                : "불안 · 숲의 악몽 증가";
        state.source = "derived_from_live_monsters";
        state.disposition = "주민 협조적 (설정값)";
        state.rumors = {villagers[town * 10 + 4].line, villagers[town * 10 + 5].line};
        snapshot.towns.push_back(state);
    }
    for (const auto& monster : monsters)
    {
        monster.hp > 0 ? ++snapshot.mobsAlive : ++snapshot.mobsDead;
    }
    return snapshot;
}
