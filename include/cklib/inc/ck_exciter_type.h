#ifndef CKLIB_CK_EXCITER_TYPE_H_
#define CKLIB_CK_EXCITER_TYPE_H_

/**
 * @file ck_exciter_type.h
 * @brief Defines the public system-identification excitation type catalog.
 */

#include "cklib/inc/ck_error.h"

/**
 * @brief Lists exciters available through the public ABI.
 *
 * New public exciters must receive an explicit, non-conflicting value in
 * this catalog. Provider projects must not publish private excitation type
 * catalogs in separate headers.
 */
enum CK_EXCITER_TYPE_LIST {
    /** Range marker owned by cklib.dll / libck.so. Not registrable. */
    CK_EXCITER_TYPE_CKLIB_BEGIN = 0,

    /** Feedback relay excitation. */
    CK_EXCITER_TYPE_RELAY_FEEDBACK = 1,

    /** Slow random step excitation. SISO/MIMO is selected at creation. */
    CK_EXCITER_TYPE_SRS = 2,

    /** Beginning of the range reserved for DT excitation types. */
    CK_EXCITER_TYPE_DT_BEGIN = 1000,

    /** Beginning of the range reserved for CN excitation types. */
    CK_EXCITER_TYPE_CN_BEGIN = 2000,
};

/** @brief Public key used by the excitation factory registry. */
typedef int32_t CK_EXCITER_TYPE;

#endif  // CKLIB_CK_EXCITER_TYPE_H_
