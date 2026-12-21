#ifndef TACT_PROJECTS_01_INFANTRY_AIM_METHODS_ARMOR_HPP
#define TACT_PROJECTS_01_INFANTRY_AIM_METHODS_ARMOR_HPP

/// 像素偏差转成云台修正量。不含 TacT 类型。
inline int armor_offset(int pixel, int yaw) { return pixel - 320 + yaw; }

inline bool armor_valid(bool visible, bool has_pose) { return visible && has_pose; }

#endif
