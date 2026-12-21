#ifndef TACT_PROJECTS_03_RADAR_STATION_METHODS_PAIR_HPP
#define TACT_PROJECTS_03_RADAR_STATION_METHODS_PAIR_HPP

inline bool stamps_match(int left, int right) { return left == right; }

inline int fuse_x(int left, int right) { return (left + right) / 2; }

#endif
