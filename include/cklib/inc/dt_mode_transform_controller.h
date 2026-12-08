#ifndef CKLIB_DT_MODE_TRANSFORM_CONTROLLER_H_
#define CKLIB_DT_MODE_TRANSFORM_CONTROLLER_H_

/**
 * @file dt_mode_transform_controller.h
 * @brief Defines the interface for a discrete-time mode transform controller.
 */

#include "cklib/inc/ck_control_type.h"
#include "cklib/inc/ck_controller.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Creates an instance of a mode-transform controller.
 *
 * @deprecated New integrations should obtain the factory with
 *             ckAlgorithmGetControllerFactory(), register it with
 *             ckControllerRegister(), and create through ckCreateController().
 *             This function remains exported for source and binary API
 *             compatibility with existing cklib consumers.
 *
 * @param channelCount Number of MIMO channels.
 * @return A controller handle, or NULL if allocation fails.
 */
CK_CONTROLLER CK_C_API ckCreateDtFrcUtController(uint32_t channelCount);

/** @brief Integer parameters for the mode transform controller. */
typedef enum {
    /** @brief Process Value (unit: 0.1 degC). */
    DT_FRC_UT_PARAM_PV = 0x0000,

    /** @brief Set Value (unit: 0.1 degC). */
    DT_FRC_UT_PARAM_SV,
} DtFrcUtIntParam;

/** @brief Unsigned integer parameters for the mode transform controller. */
typedef enum {
    /** @brief Upper MV limit (unit: 0.1%, range 0-1000). Default: 1000. */
    DT_FRC_UT_PARAM_MV_LIMIT_HIGH = 0x1000,

    /** @brief Lower MV limit (unit: 0.1%, range 0-1000). Default: 0. */
    DT_FRC_UT_PARAM_MV_LIMIT_LOW,

    /** @brief Sample period in 10 ms units. Default: 100 (1.0 s). */
    DT_FRC_UT_PARAM_PERIOD,

    /** @brief Active channel index for set/get operations. */
    DT_FRC_UT_PARAM_ACTIVE_CHANNEL,

    /** @brief Total channel count configured at create time (read-only). */
    DT_FRC_UT_PARAM_CHANNEL_COUNT,
} DtFrcUtUIntParam;

/** @brief Floating-point parameters for the mode transform controller. */
typedef enum {
    /** @brief Proportional gain (kp). */
    DT_FRC_UT_PARAM_KP = 0x2000,

    /** @brief Integral gain (ki). */
    DT_FRC_UT_PARAM_KI,

    /** @brief Derivative gain (kd). */
    DT_FRC_UT_PARAM_KD,

    /** @brief Second derivative gain (kdd). */
    DT_FRC_UT_PARAM_KDD,

    /** @brief First derivative filter time constant Tf1 (seconds). */
    DT_FRC_UT_PARAM_TF1,

    /** @brief Second derivative filter time constant Tf2 (seconds). */
    DT_FRC_UT_PARAM_TF2,

    /** @brief Setpoint pre-filter reference model time constant
     *  T_ref (seconds). */
    DT_FRC_UT_PARAM_T_REF,

    /** @brief Setpoint pre-filter velocity feed-forward coefficient a1. */
    DT_FRC_UT_PARAM_A1,

    /** @brief Setpoint pre-filter acceleration feed-forward coefficient a2. */
    DT_FRC_UT_PARAM_A2,

    /** @brief Tracking anti-windup time constant Tt (seconds). */
    DT_FRC_UT_PARAM_TT,

    /** @brief MIMO anti-windup back-calculation input in mode space. */
    DT_FRC_UT_PARAM_E_CLIP_MODE,

    /** @brief Last computed setpoint pre-filter output (degC). Read-only. */
    DT_FRC_UT_PARAM_FILTERED_SP,

    /** @brief Last computed MV output (percent). Read-only. */
    DT_FRC_UT_PARAM_MV,

    /** @brief Last computed control error e (degC). Read-only. */
    DT_FRC_UT_PARAM_ERROR,

    /** @brief Last P term contribution (percent). Read-only. */
    DT_FRC_UT_PARAM_P_TERM,

    /** @brief Last I term contribution (percent). Read-only. */
    DT_FRC_UT_PARAM_I_TERM,

    /** @brief Last D term contribution (percent). Read-only. */
    DT_FRC_UT_PARAM_D_TERM,

    /** @brief Last DD term contribution (percent). Read-only. */
    DT_FRC_UT_PARAM_DD_TERM,

    /** @brief Ambient temperature for mode transform (degC). */
    DT_FRC_UT_PARAM_AMBIENT_TEMP,
} DtFrcUtFloatParam;

/**
 * @brief Floating-point array parameters for the mode transform controller.
 *
 * Required element count is channelCount * channelCount (row-major n x n).
 */
typedef enum {
    /** @brief W1 transformation matrix (n x n, row-major). */
    DT_FRC_UT_PARAM_W1 = 0x4000,

    /** @brief W2 transformation matrix (n x n, row-major). */
    DT_FRC_UT_PARAM_W2,

    /** @brief Inverse of W1 matrix (n x n, row-major). */
    DT_FRC_UT_PARAM_W1_INV,
} DtFrcUtFloatArrayParam;

/** @brief Boolean parameters for the mode transform controller. */
typedef enum {
    /** @brief Enable/disable setpoint pre-filter. Default: true. */
    DT_FRC_UT_PARAM_ENABLE_PREFILTER = 0x3000,
} DtFrcUtBoolParam;

#ifdef __cplusplus
}
#endif

#endif  // CKLIB_DT_MODE_TRANSFORM_CONTROLLER_H_
