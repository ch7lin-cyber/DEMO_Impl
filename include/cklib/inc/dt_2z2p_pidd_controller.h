#ifndef CKLIB_DT_2Z2P_PIDD_CONTROLLER_H_
#define CKLIB_DT_2Z2P_PIDD_CONTROLLER_H_

/**
 * @file dt_2z2p_pidd_controller.h
 * @brief Defines the interface for a discrete-time FRC controller tuned via
 *        QFT (Quantitative Feedback Theory).
 *
 * FRC stands for Foresight Robust Controller in the
 * dt_2z2p_pidd_controller.
 *
 * Gains (kp, ki, kd, kdd) are produced offline by the SOPDT identification
 * + QFT optimisation tool and loaded at runtime via
 * ckControllerSetFloatParam().
 */

#include "cklib/inc/ck_control_type.h"
#include "cklib/inc/ck_controller.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Creates an instance of a discrete-time FRC controller.
 *
 * @deprecated New integrations should obtain the factory with
 *             ckAlgorithmGetControllerFactory(), register it with
 *             ckControllerRegister(), and create through ckCreateController().
 *             This function remains exported for source and binary API
 *             compatibility with existing cklib consumers.
 *
 * @return A controller handle, or NULL if allocation fails.
 */
CK_CONTROLLER CK_C_API ckCreateDtFrcController(void);

/**
 * @brief Integer parameters for the FRC controller.
 */
typedef enum {
    /**
     * @brief Process Value encoded as signed Q16 degrees for integer APIs.
     * @details Float parameter APIs accept and return ordinary degrees.
     */
    DT_FRC_PARAM_PV = 0x0000,

    /**
     * @brief Set Value encoded as signed Q16 degrees for integer APIs.
     * @details Float parameter APIs accept and return ordinary degrees.
     */
    DT_FRC_PARAM_SV,
} DtFrcIntParam;

/**
 * @brief Unsigned integer parameters for the FRC controller.
 */
typedef enum {
    /** @brief Upper output limit (unit: 0.1%, range 0-1000). Default: 1000. */
    DT_FRC_PARAM_MV_LIMIT_HIGH = 0x1000,

    /** @brief Lower output limit (unit: 0.1%, range 0-1000). Default: 0. */
    DT_FRC_PARAM_MV_LIMIT_LOW,

    /** @brief Sample period in 10ms units (e.g. 100 = 1.0s). Default: 100. */
    DT_FRC_PARAM_PERIOD,
} DtFrcUIntParam;

/**
 * @brief Floating-point parameters for the FRC controller.
 *
 * All gain and filter parameters are set using ckControllerSetFloatParam().
 */
typedef enum {
    /** @brief Proportional gain kp (from QFT tuning). */
    DT_FRC_PARAM_KP = 0x2000,

    /** @brief Integral gain ki (from QFT tuning). */
    DT_FRC_PARAM_KI,

    /** @brief Derivative gain kd (from QFT tuning). */
    DT_FRC_PARAM_KD,

    /** @brief Second-derivative gain kdd (from QFT tuning). */
    DT_FRC_PARAM_KDD,

    /**
     * @brief First derivative filter time constant Tf1 (seconds).
     * @details Used to filter the derivative term. Default: 0.1s.
     *          Set to 0 to disable filtering.
     */
    DT_FRC_PARAM_TF1,

    /**
     * @brief Second derivative filter time constant Tf2 (seconds).
     * @details Used to filter the second-derivative term. Default: 0.1s.
     *          Set to 0 to disable filtering.
     */
    DT_FRC_PARAM_TF2,

    /**
     * @brief Reference model time constant T_ref (seconds).
     * @details Controls the setpoint pre-filter speed. Default: 1.0s.
     *          Set to 0 to disable the reference model pre-filter.
     */
    DT_FRC_PARAM_T_REF,

    /**
     * @brief Setpoint pre-filter velocity feed-forward coefficient a1.
     * @details From QFT tuning. Default: 0.
     */
    DT_FRC_PARAM_A1,

    /**
     * @brief Setpoint pre-filter acceleration feed-forward coefficient a2.
     * @details From QFT tuning. Default: 0.
     */
    DT_FRC_PARAM_A2,

    /**
     * @brief Last computed setpoint pre-filter output (degrees). Read-only.
     * @details Corresponds to FilteredSP in control_result_cklib.csv.
     */
    DT_FRC_PARAM_FILTERED_SP,

    /**
     * @brief Last computed MV output (percent, 0.0-100.0). Read-only.
     * @details Returns the un-quantized float MV before the integer conversion
     *          stored in output->mv[0].  Use this for high-resolution logging.
     */
    DT_FRC_PARAM_MV,

    /** @brief Last computed P term (kp * e, percent). Read-only. */
    DT_FRC_PARAM_P_TERM,

    /** @brief Last computed I term (integral before anti-windup
     *         update, percent). Read-only. */
    DT_FRC_PARAM_I_TERM,

    /** @brief Last computed D term (kd * dFilt1, percent). Read-only. */
    DT_FRC_PARAM_D_TERM,

    /** @brief Last computed DD term (kdd * ddFilt, percent). Read-only. */
    DT_FRC_PARAM_DD_TERM,
} DtFrcFloatParam;

#ifdef __cplusplus
}
#endif

#endif  // CKLIB_DT_2Z2P_PIDD_CONTROLLER_H_
