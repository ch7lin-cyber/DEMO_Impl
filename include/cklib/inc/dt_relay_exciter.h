#ifndef CKLIB_DT_RELAY_EXCITER_H_
#define CKLIB_DT_RELAY_EXCITER_H_

/**
 * @file dt_relay_exciter.h
 * @brief Parameters exposed by the discrete-time relay-feedback exciter.
 */

#include "cklib/inc/ck_exciter.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Unsigned integer parameters used with ckExciterGet/SetUIntParam(). */
typedef enum {
    /** Number of requested relay cycles. Writable while not running. */
    DT_RELAY_EXCITER_PARAM_CYCLES = 0x1000,

    /** Completed high/low threshold crossings. Read-only. */
    DT_RELAY_EXCITER_PARAM_CROSSINGS,

    /** Required crossings (two per cycle). Read-only. */
    DT_RELAY_EXCITER_PARAM_TARGET_CROSSINGS,
} DtRelayExciterUIntParam;

/** @brief Floating-point parameters used with ckExciterGet/SetFloatParam(). */
typedef enum {
    /** Relay target process value. */
    DT_RELAY_EXCITER_PARAM_TARGET_PV = 0x2000,

    /** High-state output percent. Values are clamped to [0, 100]. */
    DT_RELAY_EXCITER_PARAM_HIGH_MV,

    /** Low-state output percent. Values are clamped to [0, 100]. */
    DT_RELAY_EXCITER_PARAM_LOW_MV,

    /** Cooling-side hysteresis below the target process value. */
    DT_RELAY_EXCITER_PARAM_HYSTERESIS,
} DtRelayExciterFloatParam;

/** @brief Boolean status parameters used with ckExciterGetBoolParam(). */
typedef enum {
    /** True while the high relay output is active. Read-only. */
    DT_RELAY_EXCITER_PARAM_IS_HEATING = 0x3000,

    /** True when the most recent step crossed a threshold. Read-only. */
    DT_RELAY_EXCITER_PARAM_TRANSITIONED,
} DtRelayExciterBoolParam;

#ifdef __cplusplus
}
#endif

#endif  // CKLIB_DT_RELAY_EXCITER_H_
