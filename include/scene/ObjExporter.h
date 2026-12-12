#pragma once

#include <string>
#include <vector>

class CenarioArthur;
class Object;

void exportObj(const std::vector<const Object*>& objects,
               const std::string& filename);
void exportObj(const CenarioArthur& scene, const std::string& filename);
