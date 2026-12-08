#ifndef CKLIB_CK_CONTROL_TYPE_H_
#define CKLIB_CK_CONTROL_TYPE_H_

/**
 * @file ck_control_type.h
 * @brief Defines the complete public control-type catalog and namespace ranges.
 */

#include "cklib/inc/ck_error.h"

/**
 * @brief Lists every control algorithm available through the public ABI.
 *
 * New public algorithms must be assigned an explicit, non-conflicting value
 * here through the ck-interface review process. Provider projects must not
 * publish private control-type enums in separate headers.
 */
enum CK_CONTROL_TYPE_LIST {
    /**
     * @brief Beginning of the range owned by cklib.dll / libck.so.
     *
     * This is a range marker, not a selectable controller type, and cannot be
     * registered in the controller factory registry.
     */
    CK_CONTROL_TYPE_CKLIB_BEGIN = 0,

    /*
     * Values 1 and 2 are reserved for legacy internal implementations and
     * cannot be registered through the public controller registry. Published
     * controller values 3 and 4 remain unchanged to preserve the ABI.
     */

    /**
     * @brief Foresight Robust Controller (FRC).
     * @details A single-input, single-output (SISO) controller.
     */
    CK_CONTROL_TYPE_FRC = 3,

    /**
     * @brief Foresight Robust Controller for Uniform Temperature (FRC-UT).
     * @details A multi-input, multi-output (MIMO) controller for uniform
     *          temperature control.
     */
    CK_CONTROL_TYPE_FRC_UT = 4,

    /** @brief Standard parallel-form PID controller. */
    CK_CONTROL_TYPE_PID = 5,

    /** @brief Beginning of the range reserved for DT control types. */
    CK_CONTROL_TYPE_DT_BEGIN = 1000,

    /** @brief Beginning of the range reserved for CN control types. */
    CK_CONTROL_TYPE_CN_BEGIN = 2000,
};

/**
 * @brief Defines the data type for the control type.
 *
 * This type is used to select a public control algorithm listed above.
 */
typedef int32_t CK_CONTROL_TYPE;

#endif  // CKLIB_CK_CONTROL_TYPE_H_
