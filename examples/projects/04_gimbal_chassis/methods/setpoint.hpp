#ifndef TACT_PROJECTS_04_GIMBAL_CHASSIS_METHODS_SETPOINT_HPP
#define TACT_PROJECTS_04_GIMBAL_CHASSIS_METHODS_SETPOINT_HPP

inline int clamp_speed(int vx) { return vx > 40 ? 40 : vx; }

inline int follow_yaw(int measured, int target) { return target - measured; }

#endif
