#pragma once
#include <string>
#include <vector>

std::vector<std::string> ProbeClassicInventoryLines();

namespace rpg { struct Definition; }
const rpg::Definition* ProbeAtlasStats(int family,bool classic);
bool ProbeCheckAtlasStats();

namespace rpg::inventory { struct Bag; }
std::vector<std::string> ProbeEquipmentLines(const rpg::inventory::Bag& bag);
