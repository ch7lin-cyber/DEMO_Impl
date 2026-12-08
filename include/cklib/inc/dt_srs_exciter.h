#ifndef CKLIB_DT_SRS_EXCITER_H_
#define CKLIB_DT_SRS_EXCITER_H_

/** @file dt_srs_exciter.h
 *  @brief Parameters for the slow-random-step excitation algorithm.
 *
 * Heating, PI tuning/control and bias stabilization are intentionally outside
 * this exciter.  Set the stabilized U_BIAS array before start, then
 * call ckExciterStep() once per sample to obtain the excitation signal.
 */

#include "cklib/inc/ck_exciter.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    DT_SRS_EXCITER_PARAM_SEED = 0x1000,
    DT_SRS_EXCITER_PARAM_SAMPLE_COUNT,
    DT_SRS_EXCITER_PARAM_SWITCHED_CHANNEL,
} DtSrsExciterUIntParam;

typedef enum {
    DT_SRS_EXCITER_PARAM_TOTAL_TIME_S = 0x2000,
    DT_SRS_EXCITER_PARAM_STEP_AMPLITUDE,
    DT_SRS_EXCITER_PARAM_TAU_SELF_S,
    DT_SRS_EXCITER_PARAM_MIN_SWITCH_GAP_S,
    DT_SRS_EXCITER_PARAM_SIGNAL_MIN,
    DT_SRS_EXCITER_PARAM_SIGNAL_MAX,
} DtSrsExciterFloatParam;

typedef enum {
    DT_SRS_EXCITER_PARAM_U_BIAS = 0x4000,
    DT_SRS_EXCITER_PARAM_STEP_AMPLITUDE_BY_CHANNEL,
    DT_SRS_EXCITER_PARAM_TAU_SELF_S_BY_CHANNEL,
    DT_SRS_EXCITER_PARAM_SIGNAL_MIN_BY_CHANNEL,
    DT_SRS_EXCITER_PARAM_SIGNAL_MAX_BY_CHANNEL,
} DtSrsExciterFloatArrayParam;

/**
 * Array dimensions follow CK_EXCITER_CREATE_CONFIG:
 *
 * U_BIAS, STEP_AMPLITUDE_BY_CHANNEL, TAU_SELF_S_BY_CHANNEL and signal limits
 * contain signal_count values (one per manipulated input).  This open-loop
 * exciter requires feedback_count == 0.  Measuring a stabilized Y_BIAS and
 * using it for downstream identification are application responsibilities.
 *
 * Scalar step amplitude, tau and signal-limit setters apply the same value to
 * every input channel.  The array setters allow heterogeneous MIMO actuators,
 * such as separate heater and cooling-valve channels.
 */

#ifdef __cplusplus
}
#endif

#endif  // CKLIB_DT_SRS_EXCITER_H_
