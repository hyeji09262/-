#pragma once

#include "RpgProgress.h"
#include "WorldMonitor.h"

class Renderer;
namespace Hunting
{
class PrimitiveModels;
}

namespace SubwayQuest
{
void Open(Renderer& renderer, const Hunting::PrimitiveModels& models, const Rpg::Progress& progress);
void Resize(int width, int height);
void Key(unsigned char key, bool down);
void Pause();
void Update(float dt);
void Draw();
bool ConsumeExit();
void ConfigureTravel(bool enabled, bool ticketOwned);
bool ConsumeTravel();
bool TicketOwned();
bool Defeated();
void Restock(int healthPotions, int manaPotions);
void SetMonitorQuest(bool completed, const Rpg::Progress& progress);
void SyncGrowth(const Rpg::Progress& progress);
void SetMonitorSupplies(const Rpg::Progress& progress);
bool Completed();
const Rpg::Progress& Progress();
WorldMonitor::Scene MonitorSnapshot();
} // namespace SubwayQuest
