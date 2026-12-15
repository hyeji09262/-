#pragma once
#include <cstdint>
#include <algorithm>

namespace Rpg
{
constexpr int LevelCap = 35;
constexpr std::int64_t ExperienceLimit = 1000000000;
constexpr int AlleyQuestExperience = 20;
constexpr int SchoolQuestExperience = 30;
constexpr int MiaQuestExperience = 55;
constexpr int ParkQuestExperience = 45;
constexpr int SubwayQuestExperience = 30;
constexpr int CloudParkVisitorsExperience = 160;
constexpr int CloudParkCoreExperience = 220;
constexpr int CloudParkReportExperience = 160;

struct Stats
{
    int level = 1;
    int maxHealth = 60;
    int maxMana = 30;
    int attack = 10;
    int defense = 1;
};

class Progress
{
  public:
    std::int64_t totalExperience = 0;
    int coins = 0;
    int potions = 5;
    int manaPotions = 5;
    int crystals = 0;
    int skillPoints = 0;
    int learnedMagic = 0;
    Stats stats;

    void EnsureStorySupplies()
    {
        potions = (std::max)(5, potions);
        manaPotions = (std::max)(5, manaPotions);
    }

    bool BuyPotion(bool magic)
    {
        const int price = magic ? 25 : 20;
        int& quantity = magic ? manaPotions : potions;
        if (coins < price || quantity >= 99)
        {
            return false;
        }
        coins -= price;
        ++quantity;
        return true;
    }

    static int RequiredExperience(int level);
    std::int64_t LevelStart() const;
    int ExperienceInLevel() const;
    bool Award(int amount);
    bool SpendSkillPoint(int branch);
    void SyncGrowth(const Progress& source)
    {
        totalExperience = source.totalExperience;
        coins = source.coins;
        crystals = source.crystals;
        skillPoints = source.skillPoints;
        learnedMagic = source.learnedMagic;
        Recalculate();
    }
    void Recalculate();
    bool Load();
    bool Save() const;
};
} // namespace Rpg
