#ifndef CKLIB_CK_EXCITER_H_
#define CKLIB_CK_EXCITER_H_

/**
 * @file ck_exciter.h
 * @brief Common C ABI for system-identification exciters.
 *
 * Applications own system I/O, timing, safety handling, and data logging.
 * An exciter only advances its private state by one sample and
 * returns the signal that the application may apply during the next sample
 * interval.
 */

#include "cklib/inc/ck_exciter_type.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Opaque handle to a provider-owned exciter. */
typedef struct _CK_EXCITER *CK_EXCITER;

/** @brief Provider-defined parameter identifier. */
typedef int32_t CK_EXCITER_PARAM;

/**
 * @brief Excitation signal value.
 *
 * Its engineering unit and valid range are defined by the provider-specific
 * exciter parameter contract.
 */
typedef float exciter_value_t;

/** @brief Common lifecycle state reported by every exciter. */
enum CK_EXCITER_STATE_LIST {
    CK_EXCITER_STATE_IDLE = 0,
    CK_EXCITER_STATE_RUNNING,
    CK_EXCITER_STATE_DONE,
    CK_EXCITER_STATE_FAILED,
};

typedef int32_t CK_EXCITER_STATE;

#define CK_EXCITER_CREATE_CONFIG_VID 1

/** @brief Arguments shared by all exciter factories. */
typedef struct _CK_EXCITER_CREATE_CONFIG {
    uint32_t vid;
    size_t size;

    /** Number of excitation signals generated on every step. */
    uint32_t signal_count;

    /** Expected feedback channels; zero is valid for open-loop exciters. */
    uint32_t feedback_count;

    /** Nominal interval between calls to ckExciterStep(), in seconds. */
    float sample_time_s;

    /** Optional provider-defined creation context. */
    const void *user_data;
} CK_EXCITER_CREATE_CONFIG;

#define CK_EXCITER_INPUT_VID 1

/**
 * @brief Information observed immediately before an excitation step.
 *
 * `feedback` contains the system output measured before this call. A
 * feedback-driven exciter such as relay feedback may require it, while an
 * open-loop exciter such as SRS may ignore it. The provider validates the
 * required feedback count.
 */
typedef struct _CK_EXCITER_INPUT {
    uint32_t vid;
    size_t size;
    uint64_t sample_index;
    double elapsed_time_s;
    const exciter_value_t *feedback;
    size_t feedback_count;
} CK_EXCITER_INPUT;

#define CK_EXCITER_OUTPUT_VID 1

/** @brief Excitation signal and lifecycle state returned by one step. */
typedef struct _CK_EXCITER_OUTPUT {
    uint32_t vid;

    /** Dynamically allocated excitation signal array. */
    exciter_value_t *signal;

    /** Number of valid values in `signal`. */
    size_t signal_count;

    /** Allocated element capacity of `signal`. */
    size_t signal_capacity;

    /** Exciter state after this step. */
    CK_EXCITER_STATE state;
} CK_EXCITER_OUTPUT;

/** @brief Ensures an output has enough signal-buffer capacity. */
CK_ERROR CK_INTERFACE_C_API ckExciterOutputEnsureCapacity(
    CK_EXCITER_OUTPUT *output,
    size_t signal_capacity);

/** @brief Releases the signal buffer owned by an excitation output. */
CK_ERROR CK_INTERFACE_C_API ckExciterOutputFree(
    CK_EXCITER_OUTPUT *output);

/** @brief Signature of a provider-owned excitation factory. */
typedef CK_EXCITER
    (CK_CALLTYPE *ck_exciter_create_func_t)(
        const CK_EXCITER_CREATE_CONFIG *config);

/**
 * @brief Registers a factory for an excitation type.
 *
 * Register providers during application initialization. Registering the same
 * type again replaces its previous factory. The provider module must remain
 * loaded while its registration or any created object is in use.
 */
CK_ERROR CK_INTERFACE_C_API ckExciterRegister(
    CK_EXCITER_TYPE type,
    ck_exciter_create_func_t create_func);

/** @brief Creates an exciter using a registered factory. */
CK_ERROR CK_INTERFACE_C_API ckCreateExciter(
    CK_EXCITER_TYPE type,
    const CK_EXCITER_CREATE_CONFIG *config,
    CK_EXCITER *out_exciter);

/** @brief Starts a configured excitation experiment. */
CK_ERROR CK_INTERFACE_C_API ckExciterStart(
    CK_EXCITER exciter);

/**
 * @brief Advances an exciter by one sample and returns the next signal.
 *
 * The application should measure `input.feedback` before this call and apply
 * `output.signal` after it. The application remains responsible for enforcing
 * equipment safety limits before writing the signal to physical actuators.
 */
CK_ERROR CK_INTERFACE_C_API ckExciterStep(
    CK_EXCITER exciter,
    const CK_EXCITER_INPUT *input,
    CK_EXCITER_OUTPUT *output);

/** @brief Gets the current lifecycle state. */
CK_ERROR CK_INTERFACE_C_API ckExciterGetState(
    CK_EXCITER exciter,
    CK_EXCITER_STATE *state);

/** @brief Gets the registered type of an exciter. */
CK_ERROR CK_INTERFACE_C_API ckExciterGetType(
    CK_EXCITER exciter,
    CK_EXCITER_TYPE *type);

/** @brief Resets an exciter so it may be configured and started again. */
CK_ERROR CK_INTERFACE_C_API ckExciterReset(
    CK_EXCITER exciter);

/** @brief Releases a provider-owned exciter. */
CK_ERROR CK_INTERFACE_C_API ckExciterFree(
    CK_EXCITER exciter);

CK_ERROR CK_INTERFACE_C_API ckExciterGetIntParam(
    CK_EXCITER exciter,
    CK_EXCITER_PARAM type,
    int32_t *value);

CK_ERROR CK_INTERFACE_C_API ckExciterSetIntParam(
    CK_EXCITER exciter,
    CK_EXCITER_PARAM type,
    int32_t value);

CK_ERROR CK_INTERFACE_C_API ckExciterGetUIntParam(
    CK_EXCITER exciter,
    CK_EXCITER_PARAM type,
    uint32_t *value);

CK_ERROR CK_INTERFACE_C_API ckExciterSetUIntParam(
    CK_EXCITER exciter,
    CK_EXCITER_PARAM type,
    uint32_t value);

CK_ERROR CK_INTERFACE_C_API ckExciterGetEnumParam(
    CK_EXCITER exciter,
    CK_EXCITER_PARAM type,
    int32_t *value);

CK_ERROR CK_INTERFACE_C_API ckExciterSetEnumParam(
    CK_EXCITER exciter,
    CK_EXCITER_PARAM type,
    int32_t value);

CK_ERROR CK_INTERFACE_C_API ckExciterGetBoolParam(
    CK_EXCITER exciter,
    CK_EXCITER_PARAM type,
    bool *value);

CK_ERROR CK_INTERFACE_C_API ckExciterSetBoolParam(
    CK_EXCITER exciter,
    CK_EXCITER_PARAM type,
    bool value);

CK_ERROR CK_INTERFACE_C_API ckExciterGetFloatParam(
    CK_EXCITER exciter,
    CK_EXCITER_PARAM type,
    float *value);

CK_ERROR CK_INTERFACE_C_API ckExciterSetFloatParam(
    CK_EXCITER exciter,
    CK_EXCITER_PARAM type,
    float value);

CK_ERROR CK_INTERFACE_C_API ckExciterGetFloatArrayParam(
    CK_EXCITER exciter,
    CK_EXCITER_PARAM type,
    float *values,
    size_t count);

CK_ERROR CK_INTERFACE_C_API ckExciterSetFloatArrayParam(
    CK_EXCITER exciter,
    CK_EXCITER_PARAM type,
    const float *values,
    size_t count);

#ifdef __cplusplus
}
#endif

#endif  // CKLIB_CK_EXCITER_H_
