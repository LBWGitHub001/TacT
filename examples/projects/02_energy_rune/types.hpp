#ifndef TACT_PROJECTS_02_ENERGY_RUNE_TYPES_HPP
#define TACT_PROJECTS_02_ENERGY_RUNE_TYPES_HPP

#include "tact/tact.hpp"

namespace project_02_energy_rune
{
using Host = tact::Application<>;

struct Face
{
  int id = 0;
  int speed = 0;
};

struct Hit
{
  int id = 0;
  int window = 0;
};

}  // namespace project_02_energy_rune

#endif
