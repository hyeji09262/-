/*
Copyright 2022 Lee Taek Hee (Tech University of Korea)
This program is free software: you can redistribute it and/or modify
it under the terms of the What The Hell License. Do it plz.
This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY.
*/
#include "stdafx.h"
#define NOMINMAX
#include <windows.h>
#include <iostream>
#include <fstream>
#include "Renderer.h"
#include "GameInput.h"
#include "Tutorial.h"
#include "LevelOne.h"
#include "Profiler.h"
#include "RuntimeFiles.h"
#include "Prologue.h"
#include "QuestTwo.h"
#include "ParkQuest.h"
#include "SubwayQuest.h"
#include "NewTown.h"

static Renderer* g_Renderer = nullptr;
static GLFWwindow* window = nullptr;
static double previousTime = 0;
enum class GameScene
{
    Prologue,
    Hunting,
    QuestTwo,
    Park,
    Subway,
    NewTown,
    World
};

static GameScene activeScene = GameScene::Prologue;
static GameScene recoveryScene = GameScene::World;
static Rpg::Progress huntingRecoveryShop;

void CaptureGrowth()
{
    auto& growth = Tutorial::worldGrowth;
    const int previousMaxHealth = growth.stats.maxHealth;
    const int previousMaxMana = growth.stats.maxMana;
    switch (activeScene)
    {
    case GameScene::Prologue:
        growth.SyncGrowth(Prologue::Progress());
        break;
    case GameScene::QuestTwo:
        growth.SyncGrowth(QuestTwo::Progress());
        break;
    case GameScene::Park:
        growth.SyncGrowth(ParkQuest::Progress());
        break;
    case GameScene::Subway:
        growth.SyncGrowth(SubwayQuest::Progress());
        break;
    case GameScene::Hunting:
        growth.SyncGrowth(LevelOne::Progress());
        break;
    case GameScene::NewTown:
        growth.SyncGrowth(NewTown::Progress());
        break;
    case GameScene::World:
        break;
    }
    Tutorial::SyncWorldVitals(previousMaxHealth, previousMaxMana);
}

void LeavePark()
{
    ParkQuest::Pause();
    const bool rescued = ParkQuest::RescuedDog() &&
                         Tutorial::miaQuest == Tutorial::MiaQuest::ParkIncident;
    QuestTwo::StoreParkProgress(ParkQuest::Progress(), rescued);
    if (rescued)
    {
        Tutorial::miaQuest = Tutorial::MiaQuest::ReportPark;
    }
}

void OpenWorld()
{
    CaptureGrowth();
    if (activeScene == GameScene::Subway)
    {
        Tutorial::newTownTicket = SubwayQuest::TicketOwned();
        QuestTwo::StoreParkProgress(SubwayQuest::Progress(), false);
        if (SubwayQuest::Completed())
        {
            if (!Tutorial::chapterFiveComplete)
            {
                Tutorial::chapterFiveReported = false;
            }
            Tutorial::chapterFiveComplete = true;
            Tutorial::miaQuest = Tutorial::MiaQuest::Complete;
        }
    }
    if (Tutorial::recoveryShop)
    {
        Tutorial::recoveryShop->coins = Tutorial::worldGrowth.coins;
    }
    Prologue::Pause();
    QuestTwo::Pause();
    LevelOne::Pause();
    SubwayQuest::Pause();
    NewTown::Pause();
    Tutorial::SetExploration(true, Prologue::TransformationUnlocked());
    Rpg::Progress progress;
    int fragments = 0;
    if (Prologue::QuestTwoStart(progress, fragments))
    {
        progress.SyncGrowth(Tutorial::worldGrowth);
        QuestTwo::Open(true, progress, fragments);
        QuestTwo::SyncGrowth(Tutorial::worldGrowth);
        QuestTwo::Pause();
    }
    if (activeScene == GameScene::NewTown)
    {
        QuestTwo::SetMonitorSupplies(NewTown::Progress());
    }
    Tutorial::shopOpen = false;
    Rpg::Progress inventory;
    if ((activeScene != GameScene::World || recoveryScene == GameScene::World) &&
        QuestTwo::ShopProgress(inventory))
    {
        Tutorial::potions = inventory.potions;
        Tutorial::manaPotions = inventory.manaPotions;
    }
    activeScene = GameScene::World;
    glfwSetWindowTitle(window, "마법소녀 - 별빛 마을");
}

void OpenRecoveryWorld(GameScene source, const Rpg::Progress& progress)
{
    const int healthPotions = progress.potions, manaPotions = progress.manaPotions;
    OpenWorld();
    Tutorial::LeaveBuilding();
    const auto& shop = CoastalWorld::Buildings()[2];
    Tutorial::player = {CoastalWorld::DoorX(shop), CoastalWorld::DoorY(shop)};
    Tutorial::hp = (std::max)(1, Tutorial::hp);
    Tutorial::actions.height = Tutorial::actions.velocity = 0;
    Tutorial::spells.clear();
    Tutorial::particles.clear();
    std::fill(Tutorial::keys, Tutorial::keys + 256, false);
    Tutorial::potions = healthPotions;
    Tutorial::manaPotions = manaPotions;
    recoveryScene = source;
    Tutorial::recoveryShop = nullptr;
    if (source == GameScene::Hunting)
    {
        huntingRecoveryShop = progress;
        Tutorial::recoveryShop = &huntingRecoveryShop;
    }
    const char* next = source == GameScene::Prologue ? "정비 후 노란 목표를 따라 골목으로"
                       : source == GameScene::QuestTwo ? "정비 후 별빛 학교로"
                       : source == GameScene::Park ? "정비 후 중앙공원 입구 [E]"
                       : source == GameScene::Subway ? "정비 후 별빛역 입구 [E]"
                                                  : "정비 후 별빛 숲 사냥터 입구로";
    Tutorial::Say(std::string("별빛 편의점 입장 [E] · ") + next);
}

void ApplyRestock(GameScene target)
{
    if (recoveryScene != target)
    {
        return;
    }
    switch (target)
    {
    case GameScene::Prologue:
        Prologue::Restock(Tutorial::potions, Tutorial::manaPotions);
        break;
    case GameScene::QuestTwo:
        QuestTwo::Restock(Tutorial::potions, Tutorial::manaPotions);
        break;
    case GameScene::Park:
        ParkQuest::Restock(Tutorial::potions, Tutorial::manaPotions);
        break;
    case GameScene::Subway:
        SubwayQuest::Restock(Tutorial::potions, Tutorial::manaPotions);
        break;
    case GameScene::Hunting:
        huntingRecoveryShop.coins = Tutorial::worldGrowth.coins;
        LevelOne::Restock(huntingRecoveryShop);
        break;
    case GameScene::World:
    case GameScene::NewTown:
        break;
    }
    recoveryScene = GameScene::World;
    Tutorial::recoveryShop = nullptr;
}

void OpenQuestTwo()
{
    CaptureGrowth();
    Rpg::Progress inherited;
    int fragments = 4;
    const bool unlocked = Prologue::QuestTwoStart(inherited, fragments);
    inherited.SyncGrowth(Tutorial::worldGrowth);
    Prologue::Pause();
    QuestTwo::Open(unlocked, inherited, fragments);
    QuestTwo::SyncGrowth(Tutorial::worldGrowth);
    if (unlocked)
    {
        ApplyRestock(GameScene::QuestTwo);
    }
    activeScene = GameScene::QuestTwo;
    glfwSetWindowTitle(window, "마법소녀 - 2장: 학교에 숨어든 것");
}

void SetMonitorLevel(int level)
{
    CaptureGrowth();
    auto& progress = Tutorial::worldGrowth;
    const int previousMaxHealth = progress.stats.maxHealth;
    const int previousMaxMana = progress.stats.maxMana;
    progress.totalExperience = 0;
    for (int current = 1; current < level; ++current)
    {
        progress.totalExperience += Rpg::Progress::RequiredExperience(current);
    }
    progress.Recalculate();
    Tutorial::SyncWorldVitals(previousMaxHealth, previousMaxMana);
    Prologue::SyncGrowth(progress);
    QuestTwo::SyncGrowth(progress);
    ParkQuest::SyncGrowth(progress);
    SubwayQuest::SyncGrowth(progress);
    LevelOne::SyncGrowth(progress);
    NewTown::SyncGrowth(progress);
}

Rpg::Progress CurrentSupplies()
{
    Rpg::Progress supplies = Tutorial::worldGrowth;
    const Rpg::Progress* active = nullptr;
    switch (activeScene)
    {
    case GameScene::Prologue:
        active = &Prologue::Progress();
        break;
    case GameScene::QuestTwo:
        active = &QuestTwo::Progress();
        break;
    case GameScene::Park:
        active = &ParkQuest::Progress();
        break;
    case GameScene::Subway:
        active = &SubwayQuest::Progress();
        break;
    case GameScene::Hunting:
        active = &LevelOne::Progress();
        break;
    case GameScene::NewTown:
        active = &NewTown::Progress();
        break;
    case GameScene::World:
        supplies.potions = Tutorial::potions;
        supplies.manaPotions = Tutorial::manaPotions;
        break;
    }
    if (active)
    {
        supplies.coins = active->coins;
        supplies.potions = active->potions;
        supplies.manaPotions = active->manaPotions;
    }
    return supplies;
}

bool SetMonitorResource(const std::string& action, int amount)
{
    if ((action == "gold" && (amount < 0 || amount > 1000000)) ||
        ((action == "health_potions" || action == "mana_potions") &&
         (amount < 0 || amount > 99)))
    {
        return false;
    }
    if (action != "gold" && action != "health_potions" && action != "mana_potions")
    {
        return false;
    }
    CaptureGrowth();
    Rpg::Progress supplies = CurrentSupplies();
    if (action == "gold")
    {
        supplies.coins = amount;
    }
    else if (action == "health_potions")
    {
        supplies.potions = amount;
    }
    else
    {
        supplies.manaPotions = amount;
    }
    Tutorial::worldGrowth.coins = supplies.coins;
    Tutorial::potions = supplies.potions;
    Tutorial::manaPotions = supplies.manaPotions;
    huntingRecoveryShop.coins = supplies.coins;
    huntingRecoveryShop.potions = supplies.potions;
    huntingRecoveryShop.manaPotions = supplies.manaPotions;
    Prologue::SetMonitorSupplies(supplies);
    QuestTwo::SetMonitorSupplies(supplies);
    ParkQuest::SetMonitorSupplies(supplies);
    SubwayQuest::SetMonitorSupplies(supplies);
    NewTown::SetMonitorSupplies(supplies);
    LevelOne::SetMonitorSupplies(supplies);
    return true;
}

bool SetMonitorQuest(const std::string& target)
{
    int stage = -1;
    const char* choices[] = {"prologue", "main1", "main2", "mia", "park",
                             "after_park", "subway", "after_subway", "new_town",
                             "cloud_quest2", "after_cloud", "amusement_park",
                             "park_boss", "after_amusement"};
    for (int i = 0; i < 14; ++i)
    {
        if (target == choices[i])
        {
            stage = i;
            break;
        }
    }
    if (stage < 0)
    {
        return false;
    }

    Rpg::Progress progress;
    const int milestones[] = {0, 0, Rpg::AlleyQuestExperience,
                              Rpg::AlleyQuestExperience + Rpg::SchoolQuestExperience,
                              Rpg::AlleyQuestExperience + Rpg::SchoolQuestExperience +
                                  Rpg::MiaQuestExperience,
                              Rpg::AlleyQuestExperience + Rpg::SchoolQuestExperience +
                                  Rpg::MiaQuestExperience + Rpg::ParkQuestExperience,
                              Rpg::AlleyQuestExperience + Rpg::SchoolQuestExperience +
                                  Rpg::MiaQuestExperience + Rpg::ParkQuestExperience,
                              Rpg::AlleyQuestExperience + Rpg::SchoolQuestExperience +
                                  Rpg::MiaQuestExperience + Rpg::ParkQuestExperience +
                                  Rpg::SubwayQuestExperience,
                              Rpg::AlleyQuestExperience + Rpg::SchoolQuestExperience +
                                  Rpg::MiaQuestExperience + Rpg::ParkQuestExperience +
                                  Rpg::SubwayQuestExperience,
                              Rpg::AlleyQuestExperience + Rpg::SchoolQuestExperience +
                                  Rpg::MiaQuestExperience + Rpg::ParkQuestExperience +
                                  Rpg::SubwayQuestExperience + 100,
                              Rpg::AlleyQuestExperience + Rpg::SchoolQuestExperience +
                                  Rpg::MiaQuestExperience + Rpg::ParkQuestExperience +
                                  Rpg::SubwayQuestExperience + 100 + 140 + 120,
                              540, 540 + Rpg::CloudParkVisitorsExperience,
                              540 + Rpg::CloudParkVisitorsExperience +
                                  Rpg::CloudParkCoreExperience +
                                  Rpg::CloudParkReportExperience};
    progress.totalExperience = milestones[stage];
    progress.coins = stage >= 13 ? 1060 : stage >= 10 ? 810 : stage >= 9 ? 660
                     : stage >= 8 ? 580
                     : stage >= 7 ? 680 : stage >= 5 ? 430
                     : stage >= 3 ? 250 : stage >= 2 ? 100 : 0;
    progress.potions = stage >= 13 ? 10 : stage >= 9 ? 8 : stage >= 3 ? 7 : 5;
    progress.manaPotions = stage >= 10 ? 9 : stage >= 3 ? 7 : 5;
    progress.crystals = stage >= 13 ? 3 : stage >= 10 ? 2 : stage >= 7 ? 1 : 0;
    progress.skillPoints = stage >= 13 ? 2 : stage >= 10 ? 1 : 0;
    progress.learnedMagic = 0;
    progress.Recalculate();
    Tutorial::LeaveBuilding();
    Tutorial::worldGrowth = progress;
    Tutorial::miaQuestShortcut = false;
    Tutorial::huntingShortcut = false;
    Tutorial::miaQuest = Tutorial::MiaQuest::MeetMia;
    Tutorial::chapterFiveComplete = stage >= 7;
    Tutorial::chapterFiveReported = stage >= 8;
    Tutorial::newTownTicket = stage >= 8;
    NewTown::ResetForMonitor(stage >= 10 ? 2 : stage >= 9 ? 1 : 0);
    Tutorial::recoveryShop = nullptr;
    recoveryScene = GameScene::World;
    if (stage == 0)
    {
        Prologue::Initialize(g_Renderer);
        Prologue::SyncGrowth(progress);
    }
    else
    {
        Prologue::SetMonitorQuest(stage >= 2, progress);
    }
    if (stage >= 2)
    {
        QuestTwo::SetMonitorQuest(stage >= 3, progress);
    }
    else
    {
        QuestTwo::ResetMonitorQuest();
    }
    if (stage < 4)
    {
        ParkQuest::SetMonitorQuest(false, progress);
    }
    else if (stage >= 5)
    {
        ParkQuest::SetMonitorQuest(true, progress);
        QuestTwo::StoreParkProgress(progress, true);
    }
    SubwayQuest::SetMonitorQuest(stage >= 7, progress);
    LevelOne::SyncGrowth(progress);
    Tutorial::potions = progress.potions;
    Tutorial::manaPotions = progress.manaPotions;

    if (stage == 0)
    {
        activeScene = GameScene::Prologue;
        Prologue::ResumeFromWorld();
    }
    else if (stage == 1)
    {
        activeScene = GameScene::World;
        OpenWorld();
        Tutorial::LeaveBuilding();
        float objectiveX = 0;
        float objectiveY = 0;
        int person = 0;
        std::string objective;
        if (Prologue::WorldObjective(objectiveX, objectiveY, person, objective))
        {
            Tutorial::player = {objectiveX - 1.f, objectiveY + 1.f};
            Tutorial::Say(objective);
        }
        Tutorial::potions = progress.potions;
        Tutorial::manaPotions = progress.manaPotions;
    }
    else if (stage == 2)
    {
        activeScene = GameScene::QuestTwo;
    }
    else if (stage == 4)
    {
        Tutorial::miaQuest = Tutorial::MiaQuest::ParkIncident;
        ParkQuest::SetMonitorQuest(false, progress);
        ParkQuest::Open(*g_Renderer, Tutorial::VisualModels(), progress);
        activeScene = GameScene::Park;
    }
    else if (stage == 6)
    {
        Tutorial::miaQuest = Tutorial::MiaQuest::Complete;
        SubwayQuest::Open(*g_Renderer, Tutorial::VisualModels(), progress);
        activeScene = GameScene::Subway;
    }
    else if (stage >= 8)
    {
        Tutorial::miaQuest = Tutorial::MiaQuest::Complete;
        NewTown::Open(*g_Renderer, Tutorial::VisualModels(), progress);
        if (stage >= 11)
        {
            NewTown::SetParkMonitorStep(stage - 11);
        }
        activeScene = GameScene::NewTown;
    }
    else
    {
        Tutorial::miaQuest = stage == 3 ? Tutorial::MiaQuest::MeetMia
                                        : Tutorial::MiaQuest::Complete;
        activeScene = GameScene::World;
        OpenWorld();
        Tutorial::LeaveBuilding();
        const auto& building = CoastalWorld::Buildings()[stage == 3 ? Tutorial::StoryMall : 5];
        Tutorial::player = {CoastalWorld::DoorX(building), CoastalWorld::DoorY(building)};
    }
    Tutorial::worldGrowth = progress;
    if (activeScene == GameScene::World)
    {
        Tutorial::hp = progress.stats.maxHealth;
        Tutorial::mana = float(progress.stats.maxMana);
    }
    glfwSetWindowTitle(window, stage >= 8 ? "마법소녀 - 구름 마을"
                                : stage == 6 ? "마법소녀 - 5장: 마지막 열차"
                                : stage == 4 ? "마법소녀 - 4장: 공원의 검은 흔적"
                                : stage == 2 ? "마법소녀 - 2장: 학교에 숨어든 것"
                                : stage == 1 ? "마법소녀 - 1장: 연락이 끊긴 친구"
                                : stage == 0 ? "마법소녀 - 프롤로그"
                                             : "마법소녀 - 별빛 마을");
    return true;
}

void ProcessMonitorCommand()
{
    Performance::Scope scope("cpu.monitor.command_poll_ms");
    static auto nextPoll = Performance::Clock::time_point{};
    const auto now = Performance::Clock::now();
    if (now < nextPoll)
    {
        return;
    }
    nextPoll = now + std::chrono::milliseconds(200);
    const auto path = RuntimeFiles::MonitorPath(L"world_monitor_command.txt");
    if (path.empty())
    {
        return;
    }
    std::ifstream command(path.c_str());
    if (!command)
    {
        return;
    }
    std::string id, session, action, value, extra;
    command >> id >> session >> action >> value;
    const bool complete = !(command >> extra);
    command.close();
    DeleteFileW(path.c_str());
    if (!complete || session != WorldMonitor::SessionId() || id.empty() || id.size() > 30 ||
        !std::all_of(id.begin(), id.end(), [](unsigned char c) { return c >= '0' && c <= '9'; }))
    {
        return;
    }
    auto& status = WorldMonitor::LastControl();
    if (status.commandId == id)
    {
        return;
    }
    status.commandId = id;
    if (action == "level" && !value.empty() && value.size() <= 2 &&
        std::all_of(value.begin(), value.end(),
                    [](unsigned char c) { return c >= '0' && c <= '9'; }))
    {
        const int level = std::stoi(value);
        if (level >= 1 && level <= Rpg::LevelCap)
        {
            SetMonitorLevel(level);
            status.message = "레벨 " + std::to_string(level) + " 적용 완료";
            return;
        }
    }
    else if ((action == "gold" || action == "health_potions" ||
              action == "mana_potions") &&
             !value.empty() && value.size() <= 7 &&
             std::all_of(value.begin(), value.end(),
                         [](unsigned char c) { return c >= '0' && c <= '9'; }))
    {
        const int amount = std::stoi(value);
        if (SetMonitorResource(action, amount))
        {
            const char* name = action == "gold" ? "골드"
                               : action == "health_potions" ? "체력 물약"
                                                              : "마나 물약";
            status.message = std::string(name) + " " + std::to_string(amount) + " 적용 완료";
            return;
        }
    }
    else if (action == "quest" && SetMonitorQuest(value))
    {
        const std::string objective = activeScene == GameScene::Subway
                                          ? SubwayQuest::MonitorSnapshot().objective
                                      : activeScene == GameScene::NewTown
                                          ? NewTown::MonitorObjective()
                                      : activeScene == GameScene::World
                                          ? Tutorial::MonitorSnapshot().objective
                                          : "게임 화면의 노란 목표를 확인하세요.";
        status.message = "퀘스트 이동 완료 · 현재 목표: " + objective;
        return;
    }
    status.message = "요청을 적용하지 못했습니다.";
}

void RenderScene()
{
    static auto previousFrame = Performance::Clock::now();
    auto start = Performance::Clock::now();
    double interval = Performance::Milliseconds(previousFrame, start);
    previousFrame = start;
    g_Renderer->BeginFrame();
    if (activeScene == GameScene::Prologue)
    {
        Prologue::Draw();
    }
    else if (activeScene == GameScene::World)
    {
        Tutorial::Draw();
    }
    else if (activeScene == GameScene::Hunting)
    {
        LevelOne::Draw();
    }
    else if (activeScene == GameScene::Park)
    {
        ParkQuest::Draw();
    }
    else if (activeScene == GameScene::Subway)
    {
        SubwayQuest::Draw();
    }
    else if (activeScene == GameScene::NewTown)
    {
        NewTown::Draw();
    }
    else
    {
        QuestTwo::Draw();
    }
    g_Renderer->EndFrame();
    {
        Performance::Scope scope("cpu.present.swap_wait_ms");
        glfwSwapBuffers(window);
    }
    auto& profiler = Performance::Profiler::Get();
    profiler.Sample("cpu.frame_callback_ms", Performance::Milliseconds(start));
    const char* sceneName = activeScene == GameScene::Prologue  ? "prologue"
                            : activeScene == GameScene::World   ? "world"
                            : activeScene == GameScene::Hunting ? "level_one"
                            : activeScene == GameScene::Park    ? "park"
                            : activeScene == GameScene::Subway  ? "subway"
                            : activeScene == GameScene::NewTown ? "new_town"
                                                                : "quest_two";
    profiler.Count(activeScene == GameScene::Prologue  ? "frame.scene.prologue"
                   : activeScene == GameScene::World   ? "frame.scene.world"
                   : activeScene == GameScene::Hunting ? "frame.scene.level_one"
                   : activeScene == GameScene::Park    ? "frame.scene.park"
                   : activeScene == GameScene::Subway  ? "frame.scene.subway"
                   : activeScene == GameScene::NewTown ? "frame.scene.new_town"
                                                       : "frame.scene.quest_two");
    profiler.Frame(interval, sceneName, g_Renderer->LastFrameStats().frame);
}

void Tick(double now)
{
    Performance::Scope scope("cpu.gameplay.tick_callback_ms");
    const double elapsed = now - previousTime;
    Performance::Profiler::Get().Sample("simulation.tick_interval_ms", elapsed * 1000);
    if (elapsed > .05)
    {
        Performance::Profiler::Get().Count("simulation.delta_time_clamped");
    }
    const float dt = static_cast<float>((std::min)(elapsed, .05));
    previousTime = now;

    ProcessMonitorCommand();

    if (activeScene == GameScene::Prologue)
    {
        Prologue::Update(dt);
        if (Prologue::ConsumeWorldRequest())
        {
            if (Prologue::Defeated())
            {
                OpenRecoveryWorld(GameScene::Prologue, Prologue::Progress());
            }
            else
            {
                OpenWorld();
                Tutorial::LeaveBuilding();
                const auto& home = CoastalWorld::Buildings()[0];
                Tutorial::player = {CoastalWorld::DoorX(home), CoastalWorld::DoorY(home)};
                Tutorial::Say("학교에 가는 길입니다. 별빛 학교의 노란 출입구에서 E를 눌러 들어가세요.");
            }
        }
        if (Prologue::ConsumeQuestTwoRequest())
        {
            OpenQuestTwo();
        }
    }
    else if (activeScene == GameScene::World)
    {
        Tutorial::storyMagicUnlocked = Prologue::TransformationUnlocked();
        Tutorial::Update(dt);
        const int request = Tutorial::sceneRequest;
        Tutorial::sceneRequest = 0;
        if (request != 0)
        {
            Tutorial::paused = true;
            std::fill(Tutorial::keys, Tutorial::keys + 256, false);
            if (request == 1)
            {
                float x, y;
                int person;
                std::string objective;
                Rpg::Progress progress;
                int fragments = 0;
                if (Prologue::WorldObjective(x, y, person, objective))
                {
                    Tutorial::LeaveBuilding();
                    OpenWorld();
                    Tutorial::Say(objective);
                }
                else if (Tutorial::interior > 0 && Prologue::QuestTwoStart(progress, fragments))
                {
                    OpenQuestTwo();
                }
                else
                {
                    CaptureGrowth();
                    Prologue::SyncGrowth(Tutorial::worldGrowth);
                    ApplyRestock(GameScene::Prologue);
                    Prologue::ResumeFromWorld();
                    activeScene = GameScene::Prologue;
                    glfwSetWindowTitle(window, "마법소녀 - 메인 스토리");
                }
            }
            else if (request == 3)
            {
                const int room = Tutorial::interiorRoom;
                const auto position = Tutorial::player;
                OpenQuestTwo();
                QuestTwo::EnterFromSchool(room, position.x, position.y);
            }
            else if (request == Tutorial::ParkSceneRequest)
            {
                Rpg::Progress progress = ParkQuest::Progress();
                QuestTwo::ShopProgress(progress);
                CaptureGrowth();
                progress.SyncGrowth(Tutorial::worldGrowth);
                ParkQuest::Open(*g_Renderer, Tutorial::VisualModels(), progress);
                ApplyRestock(GameScene::Park);
                activeScene = GameScene::Park;
                glfwSetWindowTitle(window, "마법소녀 - 별빛 중앙공원");
            }
            else if (request == Tutorial::SubwaySceneRequest)
            {
                SubwayQuest::ConfigureTravel(Tutorial::chapterFiveReported,
                                             Tutorial::newTownTicket);
                Rpg::Progress progress = Tutorial::worldGrowth;
                QuestTwo::ShopProgress(progress);
                CaptureGrowth();
                progress.SyncGrowth(Tutorial::worldGrowth);
                SubwayQuest::Open(*g_Renderer, Tutorial::VisualModels(), progress);
                ApplyRestock(GameScene::Subway);
                activeScene = GameScene::Subway;
                glfwSetWindowTitle(window, "마법소녀 - 5장: 마지막 열차");
            }
            else if (request == Tutorial::NewTownSceneRequest)
            {
                CaptureGrowth();
                Rpg::Progress progress = Tutorial::worldGrowth;
                progress.potions = Tutorial::potions;
                progress.manaPotions = Tutorial::manaPotions;
                NewTown::Open(*g_Renderer, Tutorial::VisualModels(), progress);
                activeScene = GameScene::NewTown;
                glfwSetWindowTitle(window, "마법소녀 - 구름 마을");
            }
            else if (request == Tutorial::HuntingSceneRequest)
            {
                CaptureGrowth();
                LevelOne::SyncGrowth(Tutorial::worldGrowth);
                ApplyRestock(GameScene::Hunting);
                LevelOne::ResumeFromVillage();
                activeScene = GameScene::Hunting;
                glfwSetWindowTitle(window, "마법소녀 - 별빛 숲 사냥터");
            }
            else
            {
                OpenQuestTwo();
            }
        }
    }
    else if (activeScene == GameScene::Hunting)
    {
        LevelOne::Update(dt);
        if (LevelOne::ConsumeWorldRequest())
        {
            if (LevelOne::Defeated())
            {
                if (LevelOne::IsCloudHunt())
                {
                    CaptureGrowth();
                    NewTown::Open(*g_Renderer, Tutorial::VisualModels(), LevelOne::Progress());
                    NewTown::ReturnFromHunting();
                    activeScene = GameScene::NewTown;
                    glfwSetWindowTitle(window, "마법소녀 - 구름 마을");
                }
                else
                {
                    OpenRecoveryWorld(GameScene::Hunting, LevelOne::Progress());
                }
            }
            else if (LevelOne::IsCloudHunt())
            {
                CaptureGrowth();
                NewTown::Open(*g_Renderer, Tutorial::VisualModels(), LevelOne::Progress());
                NewTown::ReturnFromHunting();
                activeScene = GameScene::NewTown;
                glfwSetWindowTitle(window, "마법소녀 - 구름 마을");
            }
            else
            {
                OpenWorld();
                Tutorial::LeaveBuilding();
                Tutorial::player = {Tutorial::HuntingEntrance.x,
                                    Tutorial::HuntingEntrance.y - 1.f};
                Tutorial::Say("마을로 돌아왔습니다.");
            }
        }
    }
    else if (activeScene == GameScene::Park)
    {
        ParkQuest::Update(dt);
        if (ParkQuest::ConsumeExit())
        {
            LeavePark();
            if (ParkQuest::Defeated())
            {
                OpenRecoveryWorld(GameScene::Park, ParkQuest::Progress());
            }
            else
            {
                OpenWorld();
                const auto& park = CoastalWorld::Buildings()[Tutorial::StoryPark];
                Tutorial::player = {CoastalWorld::DoorX(park), CoastalWorld::DoorY(park)};
                Tutorial::Say(Tutorial::MiaQuestObjective());
            }
        }
    }
    else if (activeScene == GameScene::Subway)
    {
        SubwayQuest::Update(dt);
        if (SubwayQuest::ConsumeTravel())
        {
            CaptureGrowth();
            Tutorial::newTownTicket = SubwayQuest::TicketOwned();
            const Rpg::Progress progress = SubwayQuest::Progress();
            SubwayQuest::Pause();
            NewTown::Open(*g_Renderer, Tutorial::VisualModels(), progress);
            activeScene = GameScene::NewTown;
            glfwSetWindowTitle(window, "마법소녀 - 구름 마을");
        }
        else if (SubwayQuest::ConsumeExit())
        {
            if (SubwayQuest::Defeated())
            {
                OpenRecoveryWorld(GameScene::Subway, SubwayQuest::Progress());
            }
            else
            {
                OpenWorld();
                const auto& station = CoastalWorld::Buildings()[5];
                Tutorial::LeaveBuilding();
                Tutorial::player = {CoastalWorld::DoorX(station),
                                    CoastalWorld::DoorY(station) + 1.f};
                Tutorial::Say(Tutorial::MiaQuestObjective());
            }
        }
    }
    else if (activeScene == GameScene::NewTown)
    {
        NewTown::Update(dt);
        if (NewTown::ConsumeHuntingRequest())
        {
            CaptureGrowth();
            LevelOne::SyncGrowth(NewTown::Progress());
            LevelOne::Restock(NewTown::Progress());
            LevelOne::ResumeFromCloud();
            NewTown::Pause();
            activeScene = GameScene::Hunting;
            glfwSetWindowTitle(window, "마법소녀 - 구름 숲 사냥터");
        }
        else if (NewTown::ConsumeExit())
        {
            OpenWorld();
            Tutorial::LeaveBuilding();
            const auto& station = CoastalWorld::Buildings()[5];
            Tutorial::player = {CoastalWorld::DoorX(station),
                                CoastalWorld::DoorY(station) + 1.f};
            Tutorial::Say("별빛역에 도착했습니다. 티켓은 재사용할 수 있습니다.");
        }
    }
    else if (activeScene == GameScene::QuestTwo)
    {
        QuestTwo::Update(dt);
        if (QuestTwo::ConsumeWorldRequest())
        {
            if (QuestTwo::Defeated())
            {
                OpenRecoveryWorld(GameScene::QuestTwo, QuestTwo::Progress());
            }
            else
            {
                OpenWorld();
                Tutorial::LeaveBuilding();
                const auto& school = CoastalWorld::Buildings()[1];
                Tutorial::player = {CoastalWorld::DoorX(school), CoastalWorld::DoorY(school) + 1};
                Tutorial::Say(
                    QuestTwo::Finished()
                        ? "루미: 검은 조각을 아는 사람이 있어. 별빛 쇼핑몰 안내 데스크의 미아를 만나 보자!"
                        : "학교에서 나왔습니다. 노란 목표를 따라 조사를 이어갈 수 있습니다.");
            }
        }
    }

    if (WorldMonitor::Due())
    {
        Performance::Scope monitorScope("cpu.monitor.collect_ms");
        const char* active = activeScene == GameScene::World      ? "world"
                             : activeScene == GameScene::Hunting  ? "hunting"
                             : activeScene == GameScene::Park     ? "park"
                             : activeScene == GameScene::Subway   ? "subway"
                             : activeScene == GameScene::NewTown  ? "new_town"
                             : activeScene == GameScene::Prologue ? "story"
                                                                  : "quest_two";
        const char* quest = activeScene == GameScene::Prologue ? Prologue::QuestTitle()
                            : activeScene == GameScene::QuestTwo ? "2장 · 학교에 숨어든 것"
                            : activeScene == GameScene::Park ? "4장 · 공원의 검은 흔적"
                            : activeScene == GameScene::Subway ? "5장 · 마지막 열차"
                            : activeScene == GameScene::NewTown ? NewTown::QuestTitle()
                            : !QuestTwo::Finished() ? Prologue::QuestTitle()
                            : Tutorial::chapterFiveComplete
                                ? "5장 완료 · 큰 검은 조각"
                            : Tutorial::miaQuest == Tutorial::MiaQuest::Complete
                                ? "5장 · 마지막 열차"
                            : Tutorial::miaQuest >= Tutorial::MiaQuest::VisitPark
                                ? "4장 · 공원의 검은 흔적"
                                : "3장 · 미아와 검은 조각";
        const int currentLevel = activeScene == GameScene::Prologue ? Prologue::Progress().stats.level
                                 : activeScene == GameScene::QuestTwo ? QuestTwo::Progress().stats.level
                                 : activeScene == GameScene::Park ? ParkQuest::Progress().stats.level
                                 : activeScene == GameScene::Subway ? SubwayQuest::Progress().stats.level
                                 : activeScene == GameScene::Hunting ? LevelOne::Progress().stats.level
                                 : activeScene == GameScene::NewTown ? NewTown::Progress().stats.level
                                                                     : Tutorial::worldGrowth.stats.level;
        const Rpg::Progress supplies = CurrentSupplies();
        WorldMonitor::Publish(active,
                              {Tutorial::MonitorSnapshot(), LevelOne::MonitorSnapshot(),
                               Prologue::MonitorSnapshot(), QuestTwo::MonitorSnapshot(),
                               ParkQuest::MonitorSnapshot(), SubwayQuest::MonitorSnapshot(),
                               NewTown::MonitorSnapshot(Tutorial::chapterFiveComplete,
                                                        Tutorial::newTownTicket)},
                              g_Renderer->LastFrameStats().Total(),
                              currentLevel, quest, supplies.coins, supplies.potions,
                              supplies.manaPotions);
    }
}

void Resize(GLFWwindow*, int w, int h)
{
    if (w <= 0 || h <= 0)
    {
        return;
    }
    Tutorial::width = (std::max)(w, 1);
    Tutorial::height = (std::max)(h, 1);
    LevelOne::Resize(w, h);
    Prologue::Resize(w, h);
    QuestTwo::Resize(w, h);
    ParkQuest::Resize(w, h);
    SubwayQuest::Resize(w, h);
    NewTown::Resize(w, h);
    if (g_Renderer)
        g_Renderer->Resize(w, h);
}

void GameKey(unsigned char k, bool pressed)
{
    if (activeScene == GameScene::Prologue)
    {
        Prologue::Key(k, pressed);
    }
    else if (activeScene == GameScene::World)
    {
        Tutorial::Key(k, pressed);
    }
    else if (activeScene == GameScene::Hunting)
    {
        LevelOne::Key(k, pressed);
    }
    else if (activeScene == GameScene::Park)
    {
        ParkQuest::Key(k, pressed);
    }
    else if (activeScene == GameScene::Subway)
    {
        SubwayQuest::Key(k, pressed);
    }
    else if (activeScene == GameScene::NewTown)
    {
        NewTown::Key(k, pressed);
    }
    else
    {
        QuestTwo::Key(k, pressed);
    }
}

void SpecialKey(int key)
{
    if (key == GLFW_KEY_F5)
    {
        Performance::Profiler::Get().Toggle();
        return;
    }
    if (activeScene == GameScene::Prologue)
    {
        Prologue::CameraKey(key, true);
    }
}

void KeyChanged(GLFWwindow*, int key, int, int action, int)
{
    if (action != GLFW_PRESS && action != GLFW_RELEASE)
    {
        return;
    }
    const bool pressed = action == GLFW_PRESS;
    const unsigned char character = GameInput::Character(key);
    if (character != 0)
    {
        GameKey(character, pressed);
    }
    else if (pressed)
    {
        SpecialKey(key);
    }
    else
    {
        Prologue::CameraKey(key, false);
    }
}

void Iconified(GLFWwindow*, int iconified)
{
    if (iconified)
    {
        std::fill(Tutorial::keys, Tutorial::keys + 256, false);
        Tutorial::paused = true;
        LevelOne::Pause();
        Prologue::Pause();
        QuestTwo::Pause();
        ParkQuest::Pause();
        SubwayQuest::Pause();
        NewTown::Pause();
    }
}

void Close()
{
    Performance::Profiler::Get().FlushWindow();
    delete g_Renderer;
    g_Renderer = nullptr;
}

int main()
{
    SetConsoleOutputCP(CP_UTF8);

    glfwSetErrorCallback(
        [](int code, const char* description)
        {
            std::cerr << "GLFW (" << code << "): " << description << '\n';
        });
    if (!glfwInit())
    {
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);
    glfwWindowHint(GLFW_DEPTH_BITS, 0);
    glfwWindowHint(GLFW_STENCIL_BITS, 0);
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    int workX = 0;
    int workY = 0;
    int workWidth = 1280;
    int workHeight = 800;
    if (monitor)
    {
        glfwGetMonitorWorkarea(monitor, &workX, &workY, &workWidth, &workHeight);
    }
    const float windowScale = (std::max)(.1f, (std::min)(
        {1.25f, (workWidth - 64) / 1280.f, (workHeight - 96) / 800.f}));
    const int windowWidth = int(1280 * windowScale);
    const int windowHeight = int(800 * windowScale);
    window = glfwCreateWindow(windowWidth, windowHeight, "마법소녀 - 프롤로그: 평범한 아침",
                              nullptr, nullptr);
    if (!window)
    {
        glfwTerminate();
        return 1;
    }
    glfwSetWindowAspectRatio(window, 8, 5);
    if (monitor)
    {
        glfwSetWindowPos(window, workX + (workWidth - windowWidth) / 2,
                         workY + (workHeight - windowHeight) / 2);
    }
    glfwMakeContextCurrent(window);

    if (glewInit() != GLEW_OK || !GLEW_VERSION_3_3)
    {
        std::cerr << "OpenGL 3.3 초기화에 실패했습니다.\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    std::wstring logName = L"profile_" + std::to_wstring(GetCurrentProcessId()) + L"_" +
                           std::to_wstring(GetTickCount64()) + L".jsonl";
    wchar_t profileSetting[8] = {};
    GetEnvironmentVariableW(L"EMBERWICK_PROFILE", profileSetting, 8);
    if (profileSetting[0] != L'0')
    {
        Performance::Profiler::Get().Initialize(
            RuntimeFiles::Path(logName.c_str()),
            reinterpret_cast<const char*>(glGetString(GL_RENDERER)),
            reinterpret_cast<const char*>(glGetString(GL_VERSION)));
    }
    int framebufferWidth, framebufferHeight;
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
    g_Renderer = new Renderer(framebufferWidth, framebufferHeight);
    if (!g_Renderer->IsInitialized())
    {
        Close();
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    Tutorial::renderer = g_Renderer;
    Tutorial::VisualModels();
    Tutorial::Reset();
    LevelOne::Initialize(g_Renderer);
    Prologue::Initialize(g_Renderer);
    QuestTwo::Initialize(g_Renderer);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    Resize(window, framebufferWidth, framebufferHeight);
    glfwSetFramebufferSizeCallback(window, Resize);
    glfwSetKeyCallback(window, KeyChanged);
    glfwSetWindowIconifyCallback(window, Iconified);

    constexpr double tickInterval = .016;
    previousTime = glfwGetTime();
    double nextTick = previousTime + tickInterval;
    RenderScene();
    while (!glfwWindowShouldClose(window))
    {
        const double remaining = nextTick - glfwGetTime();
        if (remaining > 0)
        {
            Performance::Scope scope("cpu.window.event_wait_ms");
            glfwWaitEventsTimeout(remaining);
        }
        else
        {
            Performance::Scope scope("cpu.window.event_poll_ms");
            glfwPollEvents();
        }
        if (glfwWindowShouldClose(window))
        {
            break;
        }
        const double now = glfwGetTime();
        if (now < nextTick)
        {
            continue;
        }

        Tick(now);
        nextTick = glfwGetTime() + tickInterval;
        if (!glfwGetWindowAttrib(window, GLFW_ICONIFIED))
        {
            RenderScene();
        }
    }
    Close();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
