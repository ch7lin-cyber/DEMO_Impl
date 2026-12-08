#ifndef CKLIB_DT_PID_CONTROLLER_H_
#define CKLIB_DT_PID_CONTROLLER_H_

/** @file dt_pid_controller.h
 *  @brief Public parameters for the standard parallel-form PID controller.
 */

#include "cklib/inc/ck_controller.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Parameters used with ckControllerGet/SetFloatParam().
 *
 * The controller uses the parallel positional form:
 *   e[k] = SV[k] - PV[k]
 *   I[k] = I[k-1] + Ki * e[k] * Ts
 *   MV[k] = Kp * e[k] + I[k] + Kd * (e[k] - e[k-1]) / Ts
 *
 * I and MV are clamped to OUTPUT_MIN..OUTPUT_MAX.  The first derivative term
 * after creation/reset is zero.  INTEGRAL_PRELOAD is applied by reset.
 */
typedef enum {
    DT_PID_PARAM_PV = 0x2000,
    DT_PID_PARAM_SV,
    DT_PID_PARAM_KP,
    DT_PID_PARAM_KI,
    DT_PID_PARAM_KD,
    DT_PID_PARAM_SAMPLE_TIME_S,
    DT_PID_PARAM_OUTPUT_MIN,
    DT_PID_PARAM_OUTPUT_MAX,
    DT_PID_PARAM_INTEGRAL_PRELOAD,
    DT_PID_PARAM_INTEGRAL,
    DT_PID_PARAM_MV,
    DT_PID_PARAM_ERROR,
} DtPidFloatParam;

#ifdef __cplusplus
}
#endif

#endif  // CKLIB_DT_PID_CONTROLLER_H_
