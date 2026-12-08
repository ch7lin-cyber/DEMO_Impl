#ifndef CKLIB_CK_CONTROLLER_H_
#define CKLIB_CK_CONTROLLER_H_

/**
 * @file ck_controller.h
 * @brief Defines the base interface for all controllers in cklib.
 *
 * This file provides the core structures and function prototypes that
 * define a generic controller. All specific controller implementations
 * All public and private controller implementations should conform to this
 * interface.
 */

#include "cklib/inc/ck_control_type.h"
#include "cklib/inc/ck_error.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Defines the data type for the Manipulated Variable (MV).
 * @details The unit for this variable is 0.1 degrees.
 */
typedef int32_t control_value_t;

/**
 * @brief Version identifier for CK_OUTPUT.
 */
#define CK_OUTPUT_VID 1

/**
 * @brief Represents the output of a controller.
 *
 * This structure holds the calculated Manipulated Variable(s) (MV)
 * that the controller determines should be applied to the system.
 */
typedef struct _CK_OUTPUT {
    /** @brief Structure version identifier. */
    uint32_t vid;

    /** @brief Dynamically allocated array of Manipulated Variables. */
    control_value_t *mv;

    /**
     * @brief The number of valid MV values in the `mv` array.
     * @details This will be 1 for single-action controllers (like heat-only)
     *          and can be up to `mv_capacity`.
     */
    size_t mv_count;

    /** @brief The allocated element capacity of the `mv` array. */
    size_t mv_capacity;
} CK_OUTPUT;

/**
 * @brief Ensures CK_OUTPUT has at least the requested MV capacity.
 *
 * If the current buffer is invalid or too small, this function allocates a
 * new one and updates `vid`/`mv_capacity`. Existing valid buffers are reused.
 *
 * @param output A pointer to CK_OUTPUT to prepare.
 * @param mv_capacity Required minimum capacity.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckOutputEnsureCapacity(CK_OUTPUT *output,
                                                   size_t mv_capacity);

/**
 * @brief Frees the dynamic MV array in a CK_OUTPUT object.
 *
 * @param output A pointer to a CK_OUTPUT structure initialized by
 *               ckControllerControl() or ckAutoTuneCollectAndSignal().
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckOutputFree(CK_OUTPUT *output);

/**
 * @brief An opaque handle to a generic controller object.
 *
 * This handle represents a controller instance and is used in all
 * controller-related API functions.
 */
typedef struct _CK_CONTROLLER *CK_CONTROLLER;

/**
 * @brief Defines the data type for the control variable type.
 *
 * This type is used to specify the variable of the control algorithm to be
 * get/set with.
 */
typedef int32_t CK_CONTROLLER_PARAM;

/**
 * @brief Creation config version identifier.
 */
#define CK_CONTROLLER_CREATE_CONFIG_VID 1

/**
 * @brief Optional creation config for controllers needing extra arguments.
 */
typedef struct _CK_CONTROLLER_CREATE_CONFIG {
    /** @brief Structure version identifier. */
    uint32_t vid;

    /** @brief Structure size for forward compatibility checks. */
    size_t size;

    /** @brief Optional channel count for MIMO-like controllers. */
    uint32_t channel_count;

    /** @brief Optional user-defined pointer passed to create callback. */
    const void *user_data;
} CK_CONTROLLER_CREATE_CONFIG;

/**
 * @brief Signature for a controller creation callback.
 */
typedef CK_CONTROLLER (CK_CALLTYPE *ck_controller_create_func_t)(
    const CK_CONTROLLER_CREATE_CONFIG *config);

/**
 * @brief Registers a controller creator callback for a control type.
 *
 * If the same type is registered more than once, the latest callback replaces
 * the previous one. The callback must accept CK_CONTROLLER_CREATE_CONFIG.
 * Register providers during application initialization, before concurrent
 * controller creation begins. The module that owns `create_func` must remain
 * loaded while the registration can be used.
 *
 * Values below `CK_CONTROL_TYPE_FRC` and the `*_BEGIN` namespace markers are
 * not public controller types and cannot be registered. A provider may
 * register only a named type that has been reviewed and added to
 * `ck_control_type.h`.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerRegister(
    CK_CONTROL_TYPE type,
    ck_controller_create_func_t create_func);

/**
 * @brief Creates a controller by type using the registered callback.
 *
 * @param type Controller type.
 * @param config Required creation config shared by all controller creators.
 * @param[out] out_controller Receives created controller instance.
 */
CK_ERROR CK_INTERFACE_C_API ckCreateController(
    CK_CONTROL_TYPE type,
    const CK_CONTROLLER_CREATE_CONFIG *config,
    CK_CONTROLLER *out_controller);

/**
 * @brief Performs a single control step.
 *
 * This function executes one iteration of the control algorithm. It updates
 * the controller's internal state (e.g., error accumulation) and calculates
 * the new output Manipulated Variable(s) based on the current process
 * values and setpoints.
 *
 * @param controller A handle to the controller instance.
 * @param[out] output A pointer to a CK_OUTPUT structure to store the
 *                    calculated manipulated variables.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerControl(CK_CONTROLLER controller,
                                                CK_OUTPUT *output);

/**
 * @brief Resets the internal state of the controller.
 *
 * This function clears any accumulated values, such as integral error,
 * effectively resetting the controller to its initial state.
 *
 * @param controller A handle to the controller instance.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerReset(CK_CONTROLLER controller);

/**
 * @brief Gets the type of the controller.
 *
 * @param controller A handle to the controller instance.
 * @param[out] type A pointer to store the provider-defined controller type.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerGetType(CK_CONTROLLER controller,
                                                CK_CONTROL_TYPE *type);

/**
 * @brief Frees a controller instance and its associated resources.
 *
 * This function should be called to release the memory allocated for a
 * controller object when it is no longer needed.
 *
 * @param controller A handle to the controller instance to be freed.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerFree(CK_CONTROLLER controller);

/**
 * @brief Sets the Process Value (PV) for the controller.
 *
 * @param controller A handle to the controller instance.
 * @param value The current process value.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerSetPV(CK_CONTROLLER controller,
                                              int32_t value);

/**
 * @brief Sets the Set Value (SV) for the controller.
 *
 * @param controller A handle to the controller instance.
 * @param value The target setpoint value.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerSetSV(CK_CONTROLLER controller,
                                              int32_t value);

/**
 * @brief Sets the step time for the controller.
 *
 * @param controller A handle to the controller instance.
 * @param value The step time value. (Unit: 10ms)
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerSetStepTime(CK_CONTROLLER controller,
                                                    int32_t value);

/**
 * @brief Gets an integer parameter from the controller.
 *
 * @param controller A handle to the controller instance.
 * @param type The identifier of the parameter to be accessed with.
 * @param[out] value A pointer to store the retrieved integer value.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerGetIntParam(
    CK_CONTROLLER controller,
    CK_CONTROLLER_PARAM type,
    int32_t *value);

/**
 * @brief Sets an integer parameter for the controller.
 *
 * @param controller A handle to the controller instance.
 * @param type The identifier of the parameter to be accessed with.
 * @param value The integer value to set for the parameter.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerSetIntParam(
    CK_CONTROLLER controller,
    CK_CONTROLLER_PARAM type,
    int32_t value);

/**
 * @brief Gets an unsigned integer parameter from the controller.
 *
 * @param controller A handle to the controller instance.
 * @param type The identifier of the parameter to be accessed with.
 * @param[out] value A pointer to store the retrieved unsigned integer value.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerGetUIntParam(
    CK_CONTROLLER controller,
    CK_CONTROLLER_PARAM type,
    uint32_t *value);

/**
 * @brief Sets an unsigned integer parameter for the controller.
 *
 * @param controller A handle to the controller instance.
 * @param type The identifier of the parameter to be accessed with.
 * @param value The unsigned integer value to set for the parameter.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerSetUIntParam(
    CK_CONTROLLER controller,
    CK_CONTROLLER_PARAM type,
    uint32_t value);

/**
 * @brief Gets a boolean parameter from the controller.
 *
 * @param controller A handle to the controller instance.
 * @param type The identifier of the parameter to be accessed with.
 * @param[out] value A pointer to store the retrieved boolean value.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerGetBoolParam(
    CK_CONTROLLER controller,
    CK_CONTROLLER_PARAM type,
    bool *value);

/**
 * @brief Sets a boolean parameter for the controller.
 *
 * @param controller A handle to the controller instance.
 * @param type The identifier of the parameter to be accessed with.
 * @param value The boolean value to set for the parameter.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerSetBoolParam(
    CK_CONTROLLER controller,
    CK_CONTROLLER_PARAM type,
    bool value);

/**
 * @brief Gets an enumeration parameter from the controller.
 *
 * @param controller A handle to the controller instance.
 * @param type The identifier of the parameter to be accessed with.
 * @param[out] value A pointer to store the retrieved enumeration value.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerGetEnumParam(
    CK_CONTROLLER controller,
    CK_CONTROLLER_PARAM type,
    int32_t *value);

/**
 * @brief Sets an enumeration parameter for the controller.
 *
 * @param controller A handle to the controller instance.
 * @param type The identifier of the parameter to be accessed with.
 * @param value The enumeration value to set for the parameter.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerSetEnumParam(
    CK_CONTROLLER controller,
    CK_CONTROLLER_PARAM type,
    int32_t value);

/**
 * @brief Gets a floating-point parameter from the controller.
 *
 * @param controller A handle to the controller instance.
 * @param type The identifier of the parameter to be accessed with.
 * @param[out] value A pointer to store the retrieved float value.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerGetFloatParam(
    CK_CONTROLLER controller,
    CK_CONTROLLER_PARAM type,
    float *value);

/**
 * @brief Sets a floating-point parameter for the controller.
 *
 * @param controller A handle to the controller instance.
 * @param type The identifier of the parameter to be accessed with.
 * @param value The float value to set for the parameter.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerSetFloatParam(
    CK_CONTROLLER controller,
    CK_CONTROLLER_PARAM type,
    float value);

/**
 * @brief Gets a floating-point array parameter from the controller.
 *
 * @param controller A handle to the controller instance.
 * @param type The identifier of the parameter to be accessed with.
 * @param[out] values A pointer to the destination float array.
 * @param count Element count of `values`.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerGetFloatArrayParam(
    CK_CONTROLLER controller,
    CK_CONTROLLER_PARAM type,
    float *values,
    size_t count);

/**
 * @brief Sets a floating-point array parameter for the controller.
 *
 * @param controller A handle to the controller instance.
 * @param type The identifier of the parameter to be accessed with.
 * @param values A pointer to the source float array.
 * @param count Element count of `values`.
 * @return CK_NO_ERR on success, or an error code on failure.
 */
CK_ERROR CK_INTERFACE_C_API ckControllerSetFloatArrayParam(
    CK_CONTROLLER controller,
    CK_CONTROLLER_PARAM type,
    const float *values,
    size_t count);

/**
 * @brief Enumerates the possible control actions for a controller.
 *
 * This enumeration defines the behavior of the controller's output(s).
 */
enum CK_CONTROL_ACTION_LIST {
    /**
     * @brief Heat-only control action.
     * @details The controller provides a single output for heating,
     *          typically stored in `mv[0]`.
     */
    CK_CONTROL_ACTION_HEAT = 0,

    /**
     * @brief Cool-only control action.
     * @details The controller provides a single output for cooling,
     *          typically stored in `mv[0]`.
     */
    CK_CONTROL_ACTION_COOL = 1,

    /**
     * @brief Heat and Cool control action.
     * @details The controller provides two outputs. `mv[0]` is used for
     *          heating, and `mv[1]` is used for cooling.
     */
    CK_CONTROL_ACTION_HEAT_COOL = 2,
};

/**
 * @brief Defines the data type for the control action.
 *
 * This type is used to specify the controller's output behavior, using
 * values from #CK_CONTROL_ACTION_LIST.
 */
typedef uint8_t CK_CONTROL_ACTION;

#ifdef __cplusplus
}
#endif

#endif  // CKLIB_CK_CONTROLLER_H_
