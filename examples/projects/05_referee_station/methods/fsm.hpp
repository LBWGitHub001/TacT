#ifndef TACT_PROJECTS_05_REFEREE_STATION_METHODS_FSM_HPP
#define TACT_PROJECTS_05_REFEREE_STATION_METHODS_FSM_HPP

inline int next_phase(int phase, int hp) { return hp <= 0 ? 9 : phase; }

inline bool low_hp(int hp, int warn) { return hp <= warn; }

#endif
