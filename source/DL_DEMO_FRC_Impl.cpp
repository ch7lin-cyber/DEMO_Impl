#include "DL_DEMO_FRC_Impl.h"
#include <cmath>
#include <algorithm>
using namespace IEC::DL_SSM_CTRL_FRC_LIB;
namespace
{
    bool valid(float x)
    {
        return std::isfinite(x);
    }
    bool pct(float x)
    {
        return valid(x) && x >= 0 && x <= 100;
    }
    bool q16(float x)
    {
        return valid(x) && x >= -32768 && x < 32768;
    }
    CK_ERROR createC(CK_CONTROL_TYPE t, unsigned n, CK_CONTROLLER* h)
    {
        ck_controller_create_func_t f = nullptr;
        CK_ERROR e = ckAlgorithmGetControllerFactory(t, &f);
        if (!e) e = ckControllerRegister(t, f);
        CK_CONTROLLER_CREATE_CONFIG c = {CK_CONTROLLER_CREATE_CONFIG_VID, sizeof(c), n, nullptr};
        if (!e) e = ckCreateController(t, &c, h);
        return e;
    }
    CK_ERROR createE(CK_EXCITER_TYPE t, unsigned n, unsigned fb, float ts, CK_EXCITER* h)
    {
        ck_exciter_create_func_t f = nullptr;
        CK_ERROR e = ckAlgorithmGetExciterFactory(t, &f);
        if (!e) e = ckExciterRegister(t, f);
        CK_EXCITER_CREATE_CONFIG c = {CK_EXCITER_CREATE_CONFIG_VID, sizeof(c), n, fb, ts, nullptr};
        if (!e) e = ckCreateExciter(t, &c, h);
        return e;
    }
}

// API error handling: zero outputs, release resources and request Stage_ 4.
#define TRY(x)                         \
    do                                 \
    {                                  \
        Error = (x);                   \
        if (Error != CK_NO_ERR)         \
        {                              \
            Stop();                    \
            Stage_ = 4;                 \
            return;                    \
        }                              \
    } while (0)
#define CHECK(x)                       \
    do                                 \
    {                                  \
        if (!(x))                      \
        {                              \
            Error = CK_ERROR_INVALID_PARAMETER; \
            Stop();                    \
            Stage_ = 4;                 \
            return;                    \
        }                              \
    } while (0)


//----------------------------------------------------------------------------//
// FUNCTION_BLOCK FB_RELAY_EXCITER
// Release the instance resources and force outputs to zero.
void IEC::DL_SSM_CTRL_FRC_LIB::FB_RELAY_EXCITER::Stop()
{
    MV = 0;
    if (handle) ckExciterFree(handle);
    handle = nullptr;
    if (output.signal) ckExciterOutputFree(&output);
    output = {};
    count = 0;
    sample = 0;
}

// Initialize runtime state; input defaults are defined in the header.
void IEC::DL_SSM_CTRL_FRC_LIB::FB_RELAY_EXCITER::__Init()
{
    Stop();
    Error = 0;
    Done = false;
}

// Execute one stage per invocation; caller supplies the configured time base.
void IEC::DL_SSM_CTRL_FRC_LIB::FB_RELAY_EXCITER::__Process(
    INT& Stage_ /*VAR_IN_OUT*/)
{
    // Bind the Corner VAR_IN_OUT reference for this invocation.
    Stage = &Stage_;
    //------stage 0 / 4: idle or stop; clear MV and release resources------//
    if (Stage_ == 0 || Stage_ == 4)
    {
        Stop();
        Stage_ = 0;
        return;
    }
    //------stage 1: validate inputs, create instance and set parameters------//
    if (Stage_ == 1)
    {
        Stop();
        Error = 0;
        Done = false;
        count = 1;
        CHECK(valid(SampleTime) && SampleTime > 0);
        ts = SampleTime;
        TRY(createE(CK_EXCITER_TYPE_RELAY_FEEDBACK, count, 1, ts, &handle));
        CHECK(handle);
        CHECK(valid(SV) && pct(HighMV) && pct(LowMV) && HighMV > LowMV && valid(Hysteresis) && Hysteresis >= 0 && Cycles > 0);
        TRY(ckExciterSetUIntParam(handle, DT_RELAY_EXCITER_PARAM_CYCLES, Cycles));
        TRY(ckExciterSetFloatParam(handle, DT_RELAY_EXCITER_PARAM_TARGET_PV, SV));
        TRY(ckExciterSetFloatParam(handle, DT_RELAY_EXCITER_PARAM_HIGH_MV, HighMV));
        TRY(ckExciterSetFloatParam(handle, DT_RELAY_EXCITER_PARAM_LOW_MV, LowMV));
        TRY(ckExciterSetFloatParam(handle, DT_RELAY_EXCITER_PARAM_HYSTERESIS, Hysteresis));
        Stage_ = 2;
        return;
    }
    CHECK(handle);
    //------stage 2: allocate output buffer and prepare algorithm------//
    if (Stage_ == 2)
    {
        TRY(ckExciterOutputEnsureCapacity(&output, count));
        TRY(ckExciterStart(handle));
        Stage_ = 3;
        return;
    }
    CHECK(Stage_ == 3);
    CHECK(valid(PV));
    float feedback = PV;
    // Sample index and elapsed time are derived from the configured interval.
    CK_EXCITER_INPUT input = {CK_EXCITER_INPUT_VID, sizeof(input), sample, double(sample)*ts, &feedback, 1};
    //------stage 3: execute one excitation sample------//
    TRY(ckExciterStep(handle, &input, &output));
    ++sample;
    if (output.state == CK_EXCITER_STATE_DONE)
    {
        Done = true;
        Stop();
        Stage_ = 4;
        return;
    }
    CHECK(output.state == CK_EXCITER_STATE_RUNNING && output.signal && output.signal_count == count);
    for (unsigned i = 0; i < count; ++i) CHECK(pct(output.signal[i]));
    MV = output.signal[0];
}

//----------------------------------------------------------------------------//
// FUNCTION_BLOCK FB_SRS_EXCITER
// Release the instance resources and force outputs to zero.
void IEC::DL_SSM_CTRL_FRC_LIB::FB_SRS_EXCITER::Stop()
{
    for (unsigned i = 0; i < 16; ++i) MV[i] = 0.0f;
    if (handle) ckExciterFree(handle);
    handle = nullptr;
    if (output.signal) ckExciterOutputFree(&output);
    output = {};
    count = 0;
    sample = 0;
}

// Initialize runtime state; input defaults are defined in the header.
void IEC::DL_SSM_CTRL_FRC_LIB::FB_SRS_EXCITER::__Init()
{
    Stop();
    Error = 0;
    Done = false;
}

// Execute one stage per invocation; caller supplies the configured time base.
void IEC::DL_SSM_CTRL_FRC_LIB::FB_SRS_EXCITER::__Process(
    INT& Stage_ /*VAR_IN_OUT*/)
{
    // Bind the Corner VAR_IN_OUT reference for this invocation.
    Stage = &Stage_;
    //------stage 0 / 4: idle or stop; clear MV and release resources------//
    if (Stage_ == 0 || Stage_ == 4)
    {
        Stop();
        Stage_ = 0;
        return;
    }
    //------stage 1: validate inputs, create instance and set parameters------//
    if (Stage_ == 1)
    {
        Stop();
        Error = 0;
        Done = false;
        CHECK(ChannelCount >= 1 && ChannelCount <= 16);
        count = ChannelCount;
        CHECK(valid(SampleTime) && SampleTime > 0);
        ts = SampleTime;
        TRY(createE(CK_EXCITER_TYPE_SRS, count, 0, ts, &handle));
        CHECK(handle);
        CHECK(valid(TotalTime) && TotalTime > 0 && valid(MinSwitchGap) && MinSwitchGap >= 0 && Seed >= 0);
        for (unsigned i = 0; i < count; ++i) CHECK(pct(UBias[i]) && pct(SignalMin[i]) && pct(SignalMax[i]) && SignalMin[i] <= UBias[i] && UBias[i] <= SignalMax[i] && valid(Amplitude[i]) && Amplitude[i] >= 0 && valid(TauSelf[i]) && TauSelf[i] > 0);
        TRY(ckExciterSetUIntParam(handle, DT_SRS_EXCITER_PARAM_SEED, Seed));
        TRY(ckExciterSetFloatParam(handle, DT_SRS_EXCITER_PARAM_TOTAL_TIME_S, TotalTime));
        TRY(ckExciterSetFloatParam(handle, DT_SRS_EXCITER_PARAM_MIN_SWITCH_GAP_S, MinSwitchGap));
        // Marshal IEC arrays to native buffers for the CK API.
        float UBiasBuffer[16] = {};
        float AmplitudeBuffer[16] = {};
        float TauSelfBuffer[16] = {};
        float SignalMinBuffer[16] = {};
        float SignalMaxBuffer[16] = {};
        for (unsigned i = 0; i < count; ++i)
        {
            UBiasBuffer[i] = UBias[i];
            AmplitudeBuffer[i] = Amplitude[i];
            TauSelfBuffer[i] = TauSelf[i];
            SignalMinBuffer[i] = SignalMin[i];
            SignalMaxBuffer[i] = SignalMax[i];
        }
        TRY(ckExciterSetFloatArrayParam(handle, DT_SRS_EXCITER_PARAM_U_BIAS, UBiasBuffer, count));
        TRY(ckExciterSetFloatArrayParam(handle, DT_SRS_EXCITER_PARAM_STEP_AMPLITUDE_BY_CHANNEL, AmplitudeBuffer, count));
        TRY(ckExciterSetFloatArrayParam(handle, DT_SRS_EXCITER_PARAM_TAU_SELF_S_BY_CHANNEL, TauSelfBuffer, count));
        TRY(ckExciterSetFloatArrayParam(handle, DT_SRS_EXCITER_PARAM_SIGNAL_MIN_BY_CHANNEL, SignalMinBuffer, count));
        TRY(ckExciterSetFloatArrayParam(handle, DT_SRS_EXCITER_PARAM_SIGNAL_MAX_BY_CHANNEL, SignalMaxBuffer, count));
        Stage_ = 2;
        return;
    }
    CHECK(handle);
    //------stage 2: allocate output buffer and prepare algorithm------//
    if (Stage_ == 2)
    {
        TRY(ckExciterOutputEnsureCapacity(&output, count));
        TRY(ckExciterStart(handle));
        Stage_ = 3;
        return;
    }
    CHECK(Stage_ == 3);
    // Sample index and elapsed time are derived from the configured interval.
    CK_EXCITER_INPUT input = {CK_EXCITER_INPUT_VID, sizeof(input), sample, double(sample)*ts, nullptr, 0};
    //------stage 3: execute one excitation sample------//
    TRY(ckExciterStep(handle, &input, &output));
    ++sample;
    if (output.state == CK_EXCITER_STATE_DONE)
    {
        Done = true;
        Stop();
        Stage_ = 4;
        return;
    }
    CHECK(output.state == CK_EXCITER_STATE_RUNNING && output.signal && output.signal_count == count);
    for (unsigned i = 0; i < count; ++i) CHECK(pct(output.signal[i]));
    for (unsigned i = 0; i < count; ++i) MV[i] = output.signal[i];
}

//----------------------------------------------------------------------------//
// FUNCTION_BLOCK FB_FRC_CONTROL
// Release the instance resources and force outputs to zero.
void IEC::DL_SSM_CTRL_FRC_LIB::FB_FRC_CONTROL::Stop()
{
    MV = 0;
    if (handle) ckControllerFree(handle);
    handle = nullptr;
    if (output.mv) ckOutputFree(&output);
    output = {};
    count = 0;
}

// Initialize runtime state; input defaults are defined in the header.
void IEC::DL_SSM_CTRL_FRC_LIB::FB_FRC_CONTROL::__Init()
{
    Stop();
    Error = 0;
    Done = false;
}

// Execute one stage per invocation; caller supplies the configured time base.
void IEC::DL_SSM_CTRL_FRC_LIB::FB_FRC_CONTROL::__Process(
    INT& Stage_ /*VAR_IN_OUT*/)
{
    // Bind the Corner VAR_IN_OUT reference for this invocation.
    Stage = &Stage_;
    //------stage 0 / 4: idle or stop; clear MV and release resources------//
    if (Stage_ == 0 || Stage_ == 4)
    {
        Stop();
        Stage_ = 0;
        return;
    }
    //------stage 1: validate inputs, create instance and set parameters------//
    if (Stage_ == 1)
    {
        Stop();
        Error = 0;
        Done = false;
        count = 1;
        CHECK(Period > 0 && MVLow >= 0 && MVHigh >= MVLow && MVHigh <= 1000);
        TRY(createC(CK_CONTROL_TYPE_FRC, count, &handle));
        CHECK(handle);
        for (unsigned i = 0; i < count; ++i)
        {
            CHECK(valid(Kp));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_PARAM_KP, Kp));
            CHECK(valid(Ki));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_PARAM_KI, Ki));
            CHECK(valid(Kd));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_PARAM_KD, Kd));
            CHECK(valid(Kdd));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_PARAM_KDD, Kdd));
            CHECK(valid(Tf1));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_PARAM_TF1, Tf1));
            CHECK(valid(Tf2));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_PARAM_TF2, Tf2));
            CHECK(valid(Tref));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_PARAM_T_REF, Tref));
            CHECK(valid(A1));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_PARAM_A1, A1));
            CHECK(valid(A2));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_PARAM_A2, A2));
            TRY(ckControllerSetUIntParam(handle, DT_FRC_PARAM_MV_LIMIT_LOW, MVLow));
            TRY(ckControllerSetUIntParam(handle, DT_FRC_PARAM_MV_LIMIT_HIGH, MVHigh));
            TRY(ckControllerSetUIntParam(handle, DT_FRC_PARAM_PERIOD, Period));
        }
        Stage_ = 2;
        return;
    }
    // Stage_ 2/3: refresh live PV and SV before reset or control.
    CHECK(handle && (Stage_ == 2 || Stage_ == 3));
    CHECK(q16(SV));
    for (unsigned i = 0; i < count; ++i)
    {
        CHECK(q16(PV));
        TRY(ckControllerSetIntParam(handle, DT_FRC_PARAM_PV, static_cast<int32_t>(PV*65536.0)));
    }
    // FRC PV and SV use Q16.16 fixed-point representation.
    TRY(ckControllerSetIntParam(handle, DT_FRC_PARAM_SV, static_cast<int32_t>(SV*65536.0)));
    //------stage 2: allocate output buffer and prepare algorithm------//
    if (Stage_ == 2)
    {
        TRY(ckOutputEnsureCapacity(&output, count));
        TRY(ckControllerReset(handle));
        Stage_ = 3;
        return;
    }
    //------stage 3: execute one control step and publish MV------//
    TRY(ckControllerControl(handle, &output));
    CHECK(output.mv && output.mv_count == count);
    for (unsigned i = 0; i < count; ++i) CHECK(output.mv[i] >= 0 && output.mv[i] <= 1000);
    // Convert raw MV (0.1 percent/unit) to IEC REAL percent.
    MV = output.mv[0]*0.1f;
}

//----------------------------------------------------------------------------//
// FUNCTION_BLOCK FB_FRC_UT_CONTROL
// Release the instance resources and force outputs to zero.
void IEC::DL_SSM_CTRL_FRC_LIB::FB_FRC_UT_CONTROL::Stop()
{
    for (unsigned i = 0; i < 16; ++i) MV[i] = 0.0f;
    AveragePV = DeltaTMax = 0;
    if (handle) ckControllerFree(handle);
    handle = nullptr;
    if (output.mv) ckOutputFree(&output);
    output = {};
    count = 0;
}

// Initialize runtime state; input defaults are defined in the header.
void IEC::DL_SSM_CTRL_FRC_LIB::FB_FRC_UT_CONTROL::__Init()
{
    Stop();
    Error = 0;
    Done = false;
}

// Execute one stage per invocation; caller supplies the configured time base.
void IEC::DL_SSM_CTRL_FRC_LIB::FB_FRC_UT_CONTROL::__Process(
    INT& Stage_ /*VAR_IN_OUT*/)
{
    // Bind the Corner VAR_IN_OUT reference for this invocation.
    Stage = &Stage_;
    //------stage 0 / 4: idle or stop; clear MV and release resources------//
    if (Stage_ == 0 || Stage_ == 4)
    {
        Stop();
        Stage_ = 0;
        return;
    }
    //------stage 1: validate inputs, create instance and set parameters------//
    if (Stage_ == 1)
    {
        Stop();
        Error = 0;
        Done = false;
        CHECK(ChannelCount >= 1 && ChannelCount <= 16);
        count = ChannelCount;
        CHECK(Period > 0 && MVLow >= 0 && MVHigh >= MVLow && MVHigh <= 1000);
        TRY(createC(CK_CONTROL_TYPE_FRC_UT, count, &handle));
        CHECK(handle);
        CHECK(valid(AmbientTemp) && valid(TrackingTime) && TrackingTime > 0);
        for (unsigned i = 0; i < count * count; ++i) CHECK(valid(W1[i]) && valid(W2[i]) && valid(W1Inv[i]));
        // Marshal IEC arrays to native buffers for the CK API.
        float W1Buffer[256] = {};
        float W2Buffer[256] = {};
        float W1InvBuffer[256] = {};
        for (unsigned i = 0; i < count * count; ++i)
        {
            W1Buffer[i] = W1[i];
            W2Buffer[i] = W2[i];
            W1InvBuffer[i] = W1Inv[i];
        }
        TRY(ckControllerSetFloatArrayParam(handle, DT_FRC_UT_PARAM_W1, W1Buffer, count*count));
        TRY(ckControllerSetFloatArrayParam(handle, DT_FRC_UT_PARAM_W2, W2Buffer, count*count));
        TRY(ckControllerSetFloatArrayParam(handle, DT_FRC_UT_PARAM_W1_INV, W1InvBuffer, count*count));
        TRY(ckControllerSetFloatParam(handle, DT_FRC_UT_PARAM_AMBIENT_TEMP, AmbientTemp));
        for (unsigned i = 0; i < count; ++i)
        {
            TRY(ckControllerSetUIntParam(handle, DT_FRC_UT_PARAM_ACTIVE_CHANNEL, i));
            CHECK(valid(Kp[i]));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_UT_PARAM_KP, Kp[i]));
            CHECK(valid(Ki[i]));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_UT_PARAM_KI, Ki[i]));
            CHECK(valid(Kd[i]));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_UT_PARAM_KD, Kd[i]));
            CHECK(valid(Kdd[i]));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_UT_PARAM_KDD, Kdd[i]));
            CHECK(valid(Tf1[i]));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_UT_PARAM_TF1, Tf1[i]));
            CHECK(valid(Tf2[i]));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_UT_PARAM_TF2, Tf2[i]));
            CHECK(valid(Tref[i]));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_UT_PARAM_T_REF, Tref[i]));
            CHECK(valid(A1[i]));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_UT_PARAM_A1, A1[i]));
            CHECK(valid(A2[i]));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_UT_PARAM_A2, A2[i]));
            TRY(ckControllerSetFloatParam(handle, DT_FRC_UT_PARAM_TT, TrackingTime));
            TRY(ckControllerSetBoolParam(handle, DT_FRC_UT_PARAM_ENABLE_PREFILTER, EnablePrefilter[i]));
            TRY(ckControllerSetUIntParam(handle, DT_FRC_UT_PARAM_MV_LIMIT_LOW, MVLow));
            TRY(ckControllerSetUIntParam(handle, DT_FRC_UT_PARAM_MV_LIMIT_HIGH, MVHigh));
            TRY(ckControllerSetUIntParam(handle, DT_FRC_UT_PARAM_PERIOD, Period));
        }
        Stage_ = 2;
        return;
    }
    // Stage_ 2/3: refresh live PV and SV before reset or control.
    CHECK(handle && (Stage_ == 2 || Stage_ == 3));
    CHECK(q16(SV));
    for (unsigned i = 0; i < count; ++i)
    {
        TRY(ckControllerSetUIntParam(handle, DT_FRC_UT_PARAM_ACTIVE_CHANNEL, i));
        CHECK(q16(PV[i]));
        TRY(ckControllerSetIntParam(handle, DT_FRC_UT_PARAM_PV, static_cast<int32_t>(PV[i]*65536.0)));
    }
    // Existing FRC-UT contract: SV uses 0.1 degree/unit, PV uses Q16.16.
    TRY(ckControllerSetIntParam(handle, DT_FRC_UT_PARAM_SV, static_cast<int32_t>(SV*10.0)));
    //------stage 2: allocate output buffer and prepare algorithm------//
    if (Stage_ == 2)
    {
        TRY(ckOutputEnsureCapacity(&output, count));
        TRY(ckControllerReset(handle));
        Stage_ = 3;
        return;
    }
    //------stage 3: execute one control step and publish MV------//
    TRY(ckControllerControl(handle, &output));
    CHECK(output.mv && output.mv_count == count);
    for (unsigned i = 0; i < count; ++i) CHECK(output.mv[i] >= 0 && output.mv[i] <= 1000);
    // Convert raw MV (0.1 percent/unit) and calculate PV diagnostics.
    AveragePV = 0;
    for (unsigned i = 0; i < count; ++i)
    {
        MV[i] = output.mv[i]*0.1f;
        AveragePV += PV[i];
    }
    AveragePV /= count;
    float minPV = PV[0];
    float maxPV = PV[0];
    for (unsigned i = 1; i < count; ++i)
    {
        const float pv = PV[i];
        minPV = std::min(minPV, pv);
        maxPV = std::max(maxPV, pv);
    }
    DeltaTMax = maxPV - minPV;
}
#undef TRY
#undef CHECK
