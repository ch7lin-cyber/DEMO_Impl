#ifndef CKLIB_CK_ALGORITHM_PROVIDER_H_
#define CKLIB_CK_ALGORITHM_PROVIDER_H_

/**
 * @file ck_algorithm_provider.h
 * @brief Exposes cklib controller and exciter factories for registration.
 */

#include "cklib/inc/ck_control_type.h"
#include "cklib/inc/ck_controller.h"
#include "cklib/inc/ck_exciter.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Gets the create callback for a control type from cklib.
 *
 * The caller can register the returned callback into ck-interface via
 * ckControllerRegister(). The callback is the only controller-construction
 * entry point needed by the common interface; cklib's private controller
 * structures and algorithm source are not exposed. The returned pointer
 * remains valid while the cklib module stays loaded.
 *
 * Other algorithm DLLs/shared objects can expose an equivalent provider
 * function returning the same `ck_controller_create_func_t` type and register
 * it into the same ck-interface registry. Their public control types must
 * first be reviewed and added to ck-interface's ck_control_type.h.
 *
 * @param type Public controller type declared in ck_control_type.h.
 * @param[out] create_func Receives the callback pointer on success.
 * @return CK_NO_ERR on success; CK_ERROR_NOT_IMPLEMENTED if type is unknown.
 */
CK_ERROR CK_C_API ckAlgorithmGetControllerFactory(
    CK_CONTROL_TYPE type,
    ck_controller_create_func_t *create_func);

/**
 * @brief Gets the create callback for an excitation type from cklib.
 *
 * Register the returned callback with ckExciterRegister(), then construct an
 * instance with ckCreateExciter(). The returned pointer remains valid while
 * the cklib module stays loaded.
 *
 * @param type Public excitation type declared in ck_exciter_type.h.
 * @param[out] create_func Receives the callback pointer on success.
 * @return CK_NO_ERR on success; CK_ERROR_NOT_IMPLEMENTED if type is unknown.
 */
CK_ERROR CK_C_API ckAlgorithmGetExciterFactory(
    CK_EXCITER_TYPE type,
    ck_exciter_create_func_t *create_func);

#ifdef __cplusplus
}
#endif

#endif  // CKLIB_CK_ALGORITHM_PROVIDER_H_
