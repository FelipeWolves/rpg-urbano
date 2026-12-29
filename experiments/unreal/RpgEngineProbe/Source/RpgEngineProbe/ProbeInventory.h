#pragma once
#include "CoreTypes.h"
#include <string>
#include <vector>

inline constexpr TCHAR ProbeClassicBagTitle[] = TEXT("Modo Clássico · Mochila");
std::vector<std::string> ProbeClassicInventoryLines();

namespace rpg { struct Definition; }
const rpg::Definition* ProbeAtlasStats(int family,bool classic);
bool ProbeCheckAtlasStats();

namespace rpg::inventory { struct Bag; }
std::vector<std::string> ProbeEquipmentLines(const rpg::inventory::Bag& bag);
