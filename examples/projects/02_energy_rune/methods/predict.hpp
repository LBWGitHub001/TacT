#ifndef TACT_PROJECTS_02_ENERGY_RUNE_METHODS_PREDICT_HPP
#define TACT_PROJECTS_02_ENERGY_RUNE_METHODS_PREDICT_HPP

inline int predict_window(int speed, bool large) { return large ? speed / 2 + 4 : speed + 2; }

#endif
