#ifndef TACT_PROJECTS_01_INFANTRY_AIM_METHODS_COMMAND_HPP
#define TACT_PROJECTS_01_INFANTRY_AIM_METHODS_COMMAND_HPP

inline int command_correction(int offset, bool valid) { return valid ? offset : 0; }

#endif
