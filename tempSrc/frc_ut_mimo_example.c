#if !defined(_WIN32)
/* Expose clock_gettime()/nanosleep() when building on POSIX firmware hosts. */
#define _POSIX_C_SOURCE 200809L
#endif

/**
 * @file frc_ut_mimo_example.c
 * @brief cklib FRC-UT (MIMO uniform-temperature control) minimal example.
 *
 * This example deliberately contains only the FRC-UT control path:
 *
 *   JSON controller parameters -> create/configure FRC-UT -> read PV
 *   -> ckControllerControl() -> write MV -> repeat
 *
 * It does not contain system identification, SRS, relay autotune, SISO, CSV
 * plotting, or product-specific communication code.  To make the example
 * executable on any development PC, read_process_values() and
 * write_manipulated_values() use a tiny thermal-plant simulation.  In a real
 * product, replace only those two functions with DAQ/Modbus/PLC I/O; the
 * cklib-related code remains unchanged.
 */

#include <cklib/cklib.h>

#include <ctype.h>
#include <math.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <errno.h>
#include <time.h>
#endif

#define MAX_CHANNELS 16u
#define Q16_SCALE 65536.0

/* cklib FRC-UT uses different integer units for PV and SV:
 *   PV: Q16.16 temperature (degC * 65536)
 *   SV: 0.1 degC          (degC * 10)
 * MV returned by CK_OUTPUT is 0.1% (0..1000 => 0.0..100.0%). */
#define DEG_C_TO_PV_RAW(value) ((int32_t)((value) * Q16_SCALE))
#define DEG_C_TO_SV_RAW(value) ((int32_t)((value) * 10.0 + 0.5))
#define MV_RAW_TO_PERCENT(value) ((double)(value) * 0.1)

typedef struct {
    float kp;
    float ki;
    float kd;
    float kdd;
    float tf1;
    float tf2;
    float t_ref;
    float a1;
    float a2;
    int enable_prefilter;
} ModeParameters;

typedef struct {
    uint32_t channel_count;
    uint32_t period_10ms;
    uint32_t mv_limit_low;
    uint32_t mv_limit_high;
    float ambient_temp;
    float tracking_time;
    float w1[MAX_CHANNELS * MAX_CHANNELS];
    float w2[MAX_CHANNELS * MAX_CHANNELS];
    float w1_inv[MAX_CHANNELS * MAX_CHANNELS];
    ModeParameters mode[MAX_CHANNELS];
} ControllerParameters;

/* Ctrl+C/SIGTERM handler只設旗標，不在 signal context 內呼叫 cklib 或 I/O。
 * volatile sig_atomic_t 是標準 C 保證可由 signal handler 安全寫入的型別。 */
static volatile sig_atomic_t keep_running = 1;

static void request_safe_stop(int signal_number) {
    (void)signal_number;
    keep_running = 0;
}

/* ----------------------------------------------------------------------
 * Real-time cycle scheduler
 * ----------------------------------------------------------------------
 * 使用 monotonic clock，系統日期／NTP 校時不會改變控制週期。
 * 韌體移植時通常只需將這兩個函式替換成 RTOS tick API，例如：
 *   xTaskGetTickCount() + vTaskDelayUntil()
 * 或由硬體 Timer 固定喚醒控制 Task。
 */
static double monotonic_time_seconds(void) {
#if defined(_WIN32)
    LARGE_INTEGER counter;
    LARGE_INTEGER frequency;

    QueryPerformanceCounter(&counter);
    QueryPerformanceFrequency(&frequency);
    return (double)counter.QuadPart / (double)frequency.QuadPart;
#else
    struct timespec now;

    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
        return 0.0;
    }
    return (double)now.tv_sec + (double)now.tv_nsec * 1e-9;
#endif
}

static void wait_until_monotonic(double deadline_seconds) {
    for (;;) {
        double remaining_seconds = deadline_seconds - monotonic_time_seconds();

        if (remaining_seconds <= 0.0 || keep_running == 0) {
            return;
        }
#if defined(_WIN32)
        /* Sleep() 使用毫秒且可能提早醒來，因此保留迴圈重新檢查 deadline。
         * 最後不足 1 ms 時 Sleep(0) 讓出 CPU，再用 monotonic clock 確認。 */
        if (remaining_seconds >= 0.002) {
            Sleep((DWORD)(remaining_seconds * 1000.0) - 1u);
        } else {
            Sleep(0u);
        }
#else
        {
            struct timespec request;
            struct timespec remainder;

            request.tv_sec = (time_t)remaining_seconds;
            request.tv_nsec = (long)((remaining_seconds -
                               (double)request.tv_sec) * 1e9);
            /* 被 signal 中斷時，用剩餘時間繼續等待；Ctrl+C 會使外層
             * keep_running 檢查立即離開。 */
            while (nanosleep(&request, &remainder) != 0 && errno == EINTR &&
                   keep_running != 0) {
                request = remainder;
            }
        }
#endif
    }
}

/* ----------------------------------------------------------------------
 * Small JSON reader
 * ----------------------------------------------------------------------
 * The tuning tool's result JSON is intentionally read without an external
 * JSON dependency, so this file is easy to copy into another project.
 * Supported keys:
 *   ambientTemp, periodMs, mvLimitLow, mvLimitHigh, trackingTime,
 *   w1/W1, w2/W2, w1_inv/W1_INV, pid_params/piddQftOutputs.
 */
static const char *skip_spaces(const char *text) {
    while (text != NULL && *text != '\0' &&
           isspace((unsigned char)*text) != 0) {
        ++text;
    }
    return text;
}

static char *read_entire_file(const char *path) {
    FILE *file;
    long length;
    size_t bytes_read;
    char *text;

    file = fopen(path, "rb");
    if (file == NULL) {
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) != 0 || (length = ftell(file)) < 0 ||
        fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }

    text = (char *)malloc((size_t)length + 1u);
    if (text == NULL) {
        fclose(file);
        return NULL;
    }
    bytes_read = fread(text, 1u, (size_t)length, file);
    fclose(file);
    if (bytes_read != (size_t)length) {
        free(text);
        return NULL;
    }
    text[length] = '\0';
    return text;
}

static const char *find_json_value(const char *json, const char *key) {
    char quoted_key[96];
    const char *found;
    const char *colon;

    if (json == NULL || key == NULL ||
        snprintf(quoted_key, sizeof(quoted_key), "\"%s\"", key) <= 0) {
        return NULL;
    }
    found = strstr(json, quoted_key);
    if (found == NULL) {
        return NULL;
    }
    colon = strchr(found + strlen(quoted_key), ':');
    return (colon == NULL) ? NULL : skip_spaces(colon + 1);
}

static const char *find_matching_delimiter(const char *start,
                                            char open_char,
                                            char close_char) {
    int depth = 0;
    const char *cursor;

    if (start == NULL || *start != open_char) {
        return NULL;
    }
    for (cursor = start; *cursor != '\0'; ++cursor) {
        if (*cursor == open_char) {
            ++depth;
        } else if (*cursor == close_char && --depth == 0) {
            return cursor;
        }
    }
    return NULL;
}

static int parse_float_array(const char *value, float *output,
                             size_t capacity, size_t *count) {
    const char *cursor = skip_spaces(value);
    size_t used = 0u;

    if (cursor == NULL || output == NULL || count == NULL || *cursor != '[') {
        return -1;
    }
    ++cursor;
    for (;;) {
        char *end;
        double number;

        cursor = skip_spaces(cursor);
        if (*cursor == ']') {
            *count = used;
            return 0;
        }
        if (used >= capacity) {
            return -1;
        }
        number = strtod(cursor, &end);
        if (end == cursor || !isfinite(number)) {
            return -1;
        }
        output[used++] = (float)number;
        cursor = skip_spaces(end);
        if (*cursor == ',') {
            ++cursor;
        } else if (*cursor != ']') {
            return -1;
        }
    }
}

static int parse_number_in_object(const char *object_start,
                                  const char *object_end,
                                  const char *key,
                                  double *result) {
    char quoted_key[64];
    const char *found;
    const char *colon;
    char *end;

    if (snprintf(quoted_key, sizeof(quoted_key), "\"%s\"", key) <= 0) {
        return -1;
    }
    found = strstr(object_start, quoted_key);
    if (found == NULL || found >= object_end) {
        return -1;
    }
    colon = strchr(found + strlen(quoted_key), ':');
    if (colon == NULL || colon >= object_end) {
        return -1;
    }
    colon = skip_spaces(colon + 1);
    *result = strtod(colon, &end);
    return (end == colon || end > object_end || !isfinite(*result)) ? -1 : 0;
}

static void set_default_mode_parameters(ModeParameters *mode,
                                        uint32_t mode_index) {
    mode->kp = 1.2f;
    mode->ki = 0.03f;
    mode->kd = 5.0f;
    mode->kdd = 0.5f;
    mode->tf1 = 0.1f;
    mode->tf2 = 0.1f;
    mode->t_ref = 1.0f;
    mode->a1 = 0.0f;
    mode->a2 = 0.0f;
    /* Usually only the average-temperature mode (mode 0) needs an SV
     * prefilter.  Difference modes should react directly to imbalance. */
    mode->enable_prefilter = (mode_index == 0u) ? 1 : 0;
}

static int parse_mode_parameters(const char *value, ModeParameters *modes,
                                 size_t capacity, size_t *count) {
    const char *array_start = skip_spaces(value);
    const char *array_end;
    const char *cursor;
    size_t used = 0u;

    if (array_start == NULL || *array_start != '[') {
        return -1;
    }
    array_end = find_matching_delimiter(array_start, '[', ']');
    if (array_end == NULL) {
        return -1;
    }

    cursor = array_start + 1;
    while (cursor < array_end) {
        const char *object_end;
        double number;

        cursor = skip_spaces(cursor);
        if (*cursor == ',') {
            ++cursor;
            continue;
        }
        if (*cursor != '{') {
            ++cursor;
            continue;
        }
        if (used >= capacity) {
            return -1;
        }
        object_end = find_matching_delimiter(cursor, '{', '}');
        if (object_end == NULL || object_end > array_end) {
            return -1;
        }

        set_default_mode_parameters(&modes[used], (uint32_t)used);
#define READ_MODE_NUMBER(json_name, member)                                  \
        do {                                                                 \
            if (parse_number_in_object(cursor, object_end, (json_name),      \
                                       &number) == 0) {                       \
                modes[used].member = (float)number;                          \
            }                                                                \
        } while (0)
        READ_MODE_NUMBER("kp", kp);
        READ_MODE_NUMBER("ki", ki);
        READ_MODE_NUMBER("kd", kd);
        READ_MODE_NUMBER("kdd", kdd);
        READ_MODE_NUMBER("tf1", tf1);
        READ_MODE_NUMBER("tf2", tf2);
        READ_MODE_NUMBER("tRef", t_ref);
        READ_MODE_NUMBER("a1", a1);
        READ_MODE_NUMBER("a2", a2);
#undef READ_MODE_NUMBER
        if (parse_number_in_object(cursor, object_end, "enablePrefilter",
                                   &number) == 0) {
            modes[used].enable_prefilter = (number != 0.0) ? 1 : 0;
        }

        ++used;
        cursor = object_end + 1;
    }
    *count = used;
    return (used == 0u) ? -1 : 0;
}

static uint32_t square_matrix_dimension(size_t element_count) {
    uint32_t n;
    for (n = 1u; n <= MAX_CHANNELS; ++n) {
        if ((size_t)n * (size_t)n == element_count) {
            return n;
        }
    }
    return 0u;
}

static int read_optional_number(const char *json, const char *key,
                                double *result) {
    const char *value = find_json_value(json, key);
    char *end;
    if (value == NULL) {
        return 0;
    }
    *result = strtod(value, &end);
    return (end == value || !isfinite(*result)) ? -1 : 1;
}

static int load_controller_parameters(const char *path,
                                      ControllerParameters *parameters) {
    char *json = read_entire_file(path);
    const char *value;
    size_t w1_count = 0u;
    size_t w2_count = 0u;
    size_t inverse_count = 0u;
    size_t mode_count = 0u;
    uint32_t channel_count;
    double number;

    if (json == NULL || parameters == NULL) {
        free(json);
        return -1;
    }
    memset(parameters, 0, sizeof(*parameters));
    parameters->ambient_temp = 25.0f;
    parameters->period_10ms = 10u;     /* 100 ms */
    parameters->mv_limit_low = 0u;     /* 0.0% */
    parameters->mv_limit_high = 1000u; /* 100.0% */
    parameters->tracking_time = 1.0f;

    if (read_optional_number(json, "ambientTemp", &number) < 0) goto invalid;
    if (find_json_value(json, "ambientTemp") != NULL)
        parameters->ambient_temp = (float)number;
    if (read_optional_number(json, "periodMs", &number) < 0) goto invalid;
    if (find_json_value(json, "periodMs") != NULL)
        parameters->period_10ms = (uint32_t)(number / 10.0 + 0.5);
    if (read_optional_number(json, "mvLimitLow", &number) < 0) goto invalid;
    if (find_json_value(json, "mvLimitLow") != NULL)
        parameters->mv_limit_low = (uint32_t)(number * 10.0 + 0.5);
    if (read_optional_number(json, "mvLimitHigh", &number) < 0) goto invalid;
    if (find_json_value(json, "mvLimitHigh") != NULL)
        parameters->mv_limit_high = (uint32_t)(number * 10.0 + 0.5);
    if (read_optional_number(json, "trackingTime", &number) < 0) goto invalid;
    if (find_json_value(json, "trackingTime") != NULL)
        parameters->tracking_time = (float)number;

    value = find_json_value(json, "w1");
    if (value == NULL) value = find_json_value(json, "W1");
    if (parse_float_array(value, parameters->w1,
                          MAX_CHANNELS * MAX_CHANNELS, &w1_count) != 0)
        goto invalid;

    value = find_json_value(json, "w2");
    if (value == NULL) value = find_json_value(json, "W2");
    if (parse_float_array(value, parameters->w2,
                          MAX_CHANNELS * MAX_CHANNELS, &w2_count) != 0)
        goto invalid;

    value = find_json_value(json, "w1_inv");
    if (value == NULL) value = find_json_value(json, "W1_INV");
    if (parse_float_array(value, parameters->w1_inv,
                          MAX_CHANNELS * MAX_CHANNELS, &inverse_count) != 0)
        goto invalid;

    value = find_json_value(json, "pid_params");
    if (value == NULL) value = find_json_value(json, "piddQftOutputs");
    if (parse_mode_parameters(value, parameters->mode, MAX_CHANNELS,
                              &mode_count) != 0)
        goto invalid;

    channel_count = square_matrix_dimension(w1_count);
    if (channel_count == 0u || w2_count != w1_count ||
        inverse_count != w1_count ||
        mode_count != channel_count ||
        parameters->period_10ms == 0u ||
        parameters->mv_limit_low > parameters->mv_limit_high ||
        parameters->mv_limit_high > 1000u) {
        goto invalid;
    }
    parameters->channel_count = channel_count;
    free(json);
    return 0;

invalid:
    free(json);
    return -1;
}

/* ----------------------------------------------------------------------
 * Product I/O boundary
 * ----------------------------------------------------------------------
 * These two functions are the only simulated part of this example.
 * Replace their bodies with the target controller's actual I/O calls.
 */
static double simulated_pv[MAX_CHANNELS];
static double simulated_mv[MAX_CHANNELS];
static double simulated_ambient = 25.0;
static double simulated_sample_time_s = 0.1;

static void initialize_example_io(uint32_t channel_count, double ambient,
                                  double sample_time_s) {
    uint32_t channel;
    simulated_ambient = ambient;
    simulated_sample_time_s = sample_time_s;
    for (channel = 0u; channel < channel_count; ++channel) {
        simulated_pv[channel] = ambient + 0.15 * (double)channel;
        simulated_mv[channel] = 0.0;
    }
}

static int read_process_values(double *pv_deg_c, uint32_t channel_count) {
    uint32_t channel;

    /* Demonstration plant: each heater affects its own zone strongly and all
     * other zones weakly.  Delete this model and fill pv_deg_c[] from the
     * real temperature acquisition interface in a production application. */
    for (channel = 0u; channel < channel_count; ++channel) {
        uint32_t other;
        double cross_heating = 0.0;
        for (other = 0u; other < channel_count; ++other) {
            if (other != channel) cross_heating += simulated_mv[other];
        }
        simulated_pv[channel] += simulated_sample_time_s *
            ((simulated_ambient - simulated_pv[channel]) / 80.0 +
             0.010 * simulated_mv[channel] + 0.0008 * cross_heating);
        pv_deg_c[channel] = simulated_pv[channel];
    }
    return 0;
}

static int write_manipulated_values(const double *mv_percent,
                                    uint32_t channel_count) {
    uint32_t channel;
    /* Production replacement example:
     *   return plc_write_heater_percent(mv_percent, channel_count);
     * The function must fail safe: on an I/O error, the caller stops control. */
    for (channel = 0u; channel < channel_count; ++channel) {
        simulated_mv[channel] = mv_percent[channel];
    }
    return 0;
}

/* ----------------------------------------------------------------------
 * cklib FRC-UT integration
 * ---------------------------------------------------------------------- */
static CK_ERROR create_frc_ut_controller(uint32_t channel_count,
                                         CK_CONTROLLER *controller) {
    ck_controller_create_func_t factory = NULL;
    CK_CONTROLLER_CREATE_CONFIG create_config = {
        CK_CONTROLLER_CREATE_CONFIG_VID,
        sizeof(CK_CONTROLLER_CREATE_CONFIG),
        channel_count,
        NULL
    };
    CK_ERROR error;

    /* Registration is normally done once, on the application's initialization
     * thread.  The cklib DLL/SO must stay loaded while this factory is used. */
    error = ckAlgorithmGetControllerFactory(CK_CONTROL_TYPE_FRC_UT, &factory);
    if (error == CK_NO_ERR)
        error = ckControllerRegister(CK_CONTROL_TYPE_FRC_UT, factory);
    if (error == CK_NO_ERR)
        error = ckCreateController(CK_CONTROL_TYPE_FRC_UT, &create_config,
                                   controller);
    return error;
}

static CK_ERROR configure_frc_ut(CK_CONTROLLER controller,
                                 const ControllerParameters *parameters,
                                 const double *initial_pv,
                                 double setpoint_deg_c) {
    const size_t matrix_size = (size_t)parameters->channel_count *
                               parameters->channel_count;
    uint32_t channel;
    CK_ERROR error;

#define CK_TRY(expression) do { error = (expression); if (error != CK_NO_ERR) \
                                    return error; } while (0)
    /* W1 converts modal controller outputs back to physical heater outputs.
     * W2 converts physical temperature deviations into modal temperatures.
     * W1_INV is used by anti-windup after physical MV clipping. */
    CK_TRY(ckControllerSetFloatArrayParam(controller, DT_FRC_UT_PARAM_W1,
                                          parameters->w1, matrix_size));
    CK_TRY(ckControllerSetFloatArrayParam(controller, DT_FRC_UT_PARAM_W2,
                                          parameters->w2, matrix_size));
    CK_TRY(ckControllerSetFloatArrayParam(controller, DT_FRC_UT_PARAM_W1_INV,
                                          parameters->w1_inv, matrix_size));
    CK_TRY(ckControllerSetFloatParam(controller,
                                     DT_FRC_UT_PARAM_AMBIENT_TEMP,
                                     parameters->ambient_temp));

    /* ACTIVE_CHANNEL selects which modal channel subsequent scalar setters
     * apply to.  It must be set before gains, limits, period, and initial PV. */
    for (channel = 0u; channel < parameters->channel_count; ++channel) {
        const ModeParameters *mode = &parameters->mode[channel];
        CK_TRY(ckControllerSetUIntParam(controller,
                                        DT_FRC_UT_PARAM_ACTIVE_CHANNEL,
                                        channel));
        CK_TRY(ckControllerSetFloatParam(controller, DT_FRC_UT_PARAM_KP,
                                         mode->kp));
        CK_TRY(ckControllerSetFloatParam(controller, DT_FRC_UT_PARAM_KI,
                                         mode->ki));
        CK_TRY(ckControllerSetFloatParam(controller, DT_FRC_UT_PARAM_KD,
                                         mode->kd));
        CK_TRY(ckControllerSetFloatParam(controller, DT_FRC_UT_PARAM_KDD,
                                         mode->kdd));
        CK_TRY(ckControllerSetFloatParam(controller, DT_FRC_UT_PARAM_TF1,
                                         mode->tf1));
        CK_TRY(ckControllerSetFloatParam(controller, DT_FRC_UT_PARAM_TF2,
                                         mode->tf2));
        CK_TRY(ckControllerSetFloatParam(controller, DT_FRC_UT_PARAM_T_REF,
                                         mode->t_ref));
        CK_TRY(ckControllerSetFloatParam(controller, DT_FRC_UT_PARAM_A1,
                                         mode->a1));
        CK_TRY(ckControllerSetFloatParam(controller, DT_FRC_UT_PARAM_A2,
                                         mode->a2));
        CK_TRY(ckControllerSetFloatParam(controller, DT_FRC_UT_PARAM_TT,
                                         parameters->tracking_time));
        CK_TRY(ckControllerSetBoolParam(controller,
                    DT_FRC_UT_PARAM_ENABLE_PREFILTER,
                    mode->enable_prefilter != 0));
        CK_TRY(ckControllerSetUIntParam(controller,
                    DT_FRC_UT_PARAM_MV_LIMIT_LOW,
                    parameters->mv_limit_low));
        CK_TRY(ckControllerSetUIntParam(controller,
                    DT_FRC_UT_PARAM_MV_LIMIT_HIGH,
                    parameters->mv_limit_high));
        CK_TRY(ckControllerSetUIntParam(controller, DT_FRC_UT_PARAM_PERIOD,
                                        parameters->period_10ms));
        CK_TRY(ckControllerSetIntParam(controller, DT_FRC_UT_PARAM_PV,
                    DEG_C_TO_PV_RAW(initial_pv[channel])));
    }

    /* FRC-UT has one shared real-world temperature target for every zone. */
    CK_TRY(ckControllerSetIntParam(controller, DT_FRC_UT_PARAM_SV,
                                   DEG_C_TO_SV_RAW(setpoint_deg_c)));

    /* Reset only after all initial PVs and parameters are present.  Reset uses
     * those PVs to initialize modal/filter state and prevent a startup kick. */
    CK_TRY(ckControllerReset(controller));
#undef CK_TRY
    return CK_NO_ERR;
}

static double maximum_temperature_difference(const double *pv,
                                             uint32_t channel_count) {
    double minimum = pv[0];
    double maximum = pv[0];
    uint32_t channel;
    for (channel = 1u; channel < channel_count; ++channel) {
        if (pv[channel] < minimum) minimum = pv[channel];
        if (pv[channel] > maximum) maximum = pv[channel];
    }
    return maximum - minimum;
}

int main(int argc, char **argv) {
    const char *config_path = (argc > 1) ? argv[1] :
                              "frc_ut_mimo_controller.json";
    const double setpoint_deg_c = (argc > 2) ? atof(argv[2]) : 60.0;
    const uint32_t control_steps = (argc > 3) ?
        (uint32_t)strtoul(argv[3], NULL, 10) : 600u;
    ControllerParameters parameters;
    CK_CONTROLLER controller = NULL;
    CK_OUTPUT output = { 0 };
    double pv[MAX_CHANNELS];
    double mv[MAX_CHANNELS];
    double start_time_seconds;
    double next_deadline_seconds;
    double sample_time_seconds;
    uint32_t step;
    uint32_t channel;
    int result = EXIT_FAILURE;

    if (load_controller_parameters(config_path, &parameters) != 0) {
        fprintf(stderr, "Cannot read FRC-UT parameters from '%s'.\n",
                config_path);
        return EXIT_FAILURE;
    }
    initialize_example_io(parameters.channel_count, parameters.ambient_temp,
                          parameters.period_10ms * 0.01);
    sample_time_seconds = parameters.period_10ms * 0.01;
    if (read_process_values(pv, parameters.channel_count) != 0) {
        fprintf(stderr, "Initial PV read failed; heaters remain off.\n");
        goto cleanup;
    }
    if (create_frc_ut_controller(parameters.channel_count, &controller) !=
        CK_NO_ERR) {
        fprintf(stderr, "Cannot create cklib FRC-UT controller.\n");
        goto cleanup;
    }
    if (configure_frc_ut(controller, &parameters, pv, setpoint_deg_c) !=
        CK_NO_ERR ||
        ckOutputEnsureCapacity(&output, parameters.channel_count) != CK_NO_ERR) {
        fprintf(stderr, "Cannot configure cklib FRC-UT controller.\n");
        goto cleanup;
    }

    /* 真正產品也應在進入 control loop 前註冊停止訊號。Handler 不直接
     * 操作硬體；main loop 離開後，統一走 cleanup 將全部 MV 歸零。 */
    (void)signal(SIGINT, request_safe_stop);
#if defined(SIGTERM)
    (void)signal(SIGTERM, request_safe_stop);
#endif

    printf("FRC-UT started: %u channels, SV=%.1f degC, Ts=%.3f s\n",
           parameters.channel_count, setpoint_deg_c,
           sample_time_seconds);
    printf("Real-time periodic control is active; press Ctrl+C to stop.\n");

    /* 使用絕對時間排程而不是每圈 sleep(Ts)：
     *
     *   錯誤作法：control_work(); sleep(Ts);
     *             實際週期 = 運算時間 + Ts，會持續累積漂移。
     *
     *   此處作法：deadline += Ts; wait_until(deadline);
     *             運算時間包含在 Ts 內，長期平均週期維持固定。
     *
     * control_steps == 0 表示持續控制，直到 Ctrl+C/SIGTERM。 */
    start_time_seconds = monotonic_time_seconds();
    next_deadline_seconds = start_time_seconds;
    for (step = 0u;
         keep_running != 0 &&
         (control_steps == 0u || step < control_steps);
         ++step) {
        double cycle_finished_seconds;

        /* 1. Acquire every physical-zone temperature. */
        if (read_process_values(pv, parameters.channel_count) != 0) {
            fprintf(stderr, "PV read failed at step %u.\n", step);
            goto cleanup;
        }

        /* 2. Write each PV into its physical channel slot. */
        for (channel = 0u; channel < parameters.channel_count; ++channel) {
            if (ckControllerSetUIntParam(controller,
                    DT_FRC_UT_PARAM_ACTIVE_CHANNEL, channel) != CK_NO_ERR ||
                ckControllerSetIntParam(controller, DT_FRC_UT_PARAM_PV,
                    DEG_C_TO_PV_RAW(pv[channel])) != CK_NO_ERR) {
                fprintf(stderr, "PV update failed on channel %u.\n", channel);
                goto cleanup;
            }
        }

        /* 3. Execute exactly one MIMO control cycle.  One call calculates all
         *    physical MV channels; never call it once per channel. */
        if (ckControllerControl(controller, &output) != CK_NO_ERR ||
            output.mv_count < parameters.channel_count) {
            fprintf(stderr, "FRC-UT calculation failed at step %u.\n", step);
            goto cleanup;
        }

        /* 4. Convert 0.1% cklib output to physical percent and write all
         *    heaters together.  cklib already applies the configured limits. */
        for (channel = 0u; channel < parameters.channel_count; ++channel) {
            mv[channel] = MV_RAW_TO_PERCENT(output.mv[channel]);
        }
        if (write_manipulated_values(mv, parameters.channel_count) != 0) {
            fprintf(stderr, "MV write failed at step %u.\n", step);
            goto cleanup;
        }

        if (step % 20u == 0u || step + 1u == control_steps) {
            printf("t=%6.1fs PV=[",
                   monotonic_time_seconds() - start_time_seconds);
            for (channel = 0u; channel < parameters.channel_count; ++channel)
                printf("%s%.2f", (channel == 0u) ? "" : ", ", pv[channel]);
            printf("] MV=[");
            for (channel = 0u; channel < parameters.channel_count; ++channel)
                printf("%s%.1f", (channel == 0u) ? "" : ", ", mv[channel]);
            printf("] dTmax=%.3f\n",
                   maximum_temperature_difference(pv,
                                                  parameters.channel_count));
        }

        /* 5. 等待下一個絕對週期點。若控制與 I/O 已超過一個完整週期，
         * 不連續快速補跑舊週期；直接從目前時間重新同步，避免 MV burst。
         * 韌體正式版可在此增加 overrun counter 或 watchdog alarm。 */
        next_deadline_seconds += sample_time_seconds;
        cycle_finished_seconds = monotonic_time_seconds();
        if (cycle_finished_seconds > next_deadline_seconds) {
            fprintf(stderr,
                    "Warning: control cycle %u overrun by %.6f s; "
                    "scheduler resynchronized.\n",
                    step,
                    cycle_finished_seconds - next_deadline_seconds);
            next_deadline_seconds = cycle_finished_seconds;
        }
        wait_until_monotonic(next_deadline_seconds);
    }
    printf("Control stopped safely after %.3f s (%u cycles).\n",
           monotonic_time_seconds() - start_time_seconds, step);
    result = EXIT_SUCCESS;

cleanup:
    /* A real application must force every heater off on every exit path. */
    memset(mv, 0, sizeof(mv));
    (void)write_manipulated_values(mv, parameters.channel_count);
    ckOutputFree(&output);
    if (controller != NULL) ckControllerFree(controller);
    return result;
}
