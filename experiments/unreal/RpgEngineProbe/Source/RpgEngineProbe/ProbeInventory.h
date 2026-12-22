#pragma once
#include <string>
#include <vector>

std::vector<std::string> ProbeClassicInventoryLines();

namespace rpg::inventory { struct Bag; }
std::vector<std::string> ProbeEquipmentLines(const rpg::inventory::Bag& bag);
