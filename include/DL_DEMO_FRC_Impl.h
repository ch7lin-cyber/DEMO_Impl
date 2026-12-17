#pragma once

#include "corner_abi/iec_type.h"
#include "cklib/inc/cklib.h"

// Stage: 0 = idle, 1 = configure, 2 = prepare, 3 = run, 4 = stop.
// Preserve IEC member order and types to maintain the interface layout.
namespace IEC
{
    namespace DL_SSM_CTRL_FRC_LIB
    {

        //----------------------------------------------------------------------------//
        // FUNCTION_BLOCK FB_RELAY_EXCITER
        class FB_RELAY_EXCITER : public FUNCTION_BLOCK
        {
        public:
            // Construction and resource ownership
            FB_RELAY_EXCITER() = default;
            ~FB_RELAY_EXCITER()
            {
                Stop();
            }

            // VAR_INPUT
            REAL PV = 0; /*VAR_INPUT*/ // Process value; per-channel for MIMO.
            REAL SV = 0; /*VAR_INPUT*/ // Setpoint.
            REAL HighMV = 0; /*VAR_INPUT*/ // Upper relay output [%].
            REAL LowMV = 0; /*VAR_INPUT*/ // Lower relay output [%].
            REAL Hysteresis = 1; /*VAR_INPUT*/ // Relay switching hysteresis.
            REAL SampleTime = 0.1f; /*VAR_INPUT*/ // Excitation sample interval [s].
            DINT Cycles = 1; /*VAR_INPUT*/ // Requested relay cycles.

            // VAR_OUTPUT
            REAL MV = 0; /*VAR_OUTPUT*/ // Manipulated value [%].
            DINT Error = 0; /*VAR_OUTPUT*/ // CK API or validation error code.
            BOOL Done = false; /*VAR_OUTPUT*/ // Excitation completion flag; not set by continuous control.

            // VAR_IN_OUT
            INT* Stage = nullptr; /*VAR_IN_OUT*/

            // BASIC METHOD
            void __Init();
            virtual void __Process(INT& Stage_ /*VAR_IN_OUT*/);

        private:
            // Prevent copying of owned CK handles and buffers.
            FB_RELAY_EXCITER(const FB_RELAY_EXCITER&) = delete;
            FB_RELAY_EXCITER& operator=(const FB_RELAY_EXCITER&) = delete;

            // Release resources and clear outputs.
            void Stop();

            // Instance-local CK runtime state (not IEC pins).
            CK_EXCITER handle = nullptr; // Owned CK instance.
            CK_EXCITER_OUTPUT output = {}; // CK output buffer.
            unsigned count = 0; // Active channel count.
            uint64_t sample = 0; // Sample index.
            float ts = 0; // Cached sample interval [s].
        };

        //----------------------------------------------------------------------------//
        // FUNCTION_BLOCK FB_SRS_EXCITER
        class FB_SRS_EXCITER : public FUNCTION_BLOCK
        {
        public:
            // Construction and resource ownership
            FB_SRS_EXCITER() = default;
            ~FB_SRS_EXCITER()
            {
                Stop();
            }

            // VAR_INPUT
            INT ChannelCount = 1; /*VAR_INPUT*/ // Active channels (1 to 16).
            REAL SampleTime = 0.1f; /*VAR_INPUT*/ // Excitation sample interval [s].
            REAL TotalTime = 0; /*VAR_INPUT*/ // Excitation duration [s].
            REAL MinSwitchGap = 0; /*VAR_INPUT*/ // Minimum switching interval [s].
            DINT Seed = 1; /*VAR_INPUT*/ // Random sequence seed.
            ARRAY_1D_OF_<REAL, 0, 15> UBias = {}; /*VAR_INPUT*/ // Per-channel output bias [%].
            ARRAY_1D_OF_<REAL, 0, 15> Amplitude = {}; /*VAR_INPUT*/ // Per-channel step amplitude.
            ARRAY_1D_OF_<REAL, 0, 15> TauSelf = {}; /*VAR_INPUT*/ // Per-channel self time constant [s].
            ARRAY_1D_OF_<REAL, 0, 15> SignalMin = {}; /*VAR_INPUT*/ // Minimum excitation output [%].
            ARRAY_1D_OF_<REAL, 0, 15> SignalMax = {}; /*VAR_INPUT*/ // Maximum excitation output [%].

            // VAR_OUTPUT
            ARRAY_1D_OF_<REAL, 0, 15> MV = {}; /*VAR_OUTPUT*/ // Manipulated value [%].
            DINT Error = 0; /*VAR_OUTPUT*/ // CK API or validation error code.
            BOOL Done = false; /*VAR_OUTPUT*/ // Excitation completion flag; not set by continuous control.

            // VAR_IN_OUT
            INT* Stage = nullptr; /*VAR_IN_OUT*/

            // BASIC METHOD
            void __Init();
            virtual void __Process(INT& Stage_ /*VAR_IN_OUT*/);

        private:
            // Prevent copying of owned CK handles and buffers.
            FB_SRS_EXCITER(const FB_SRS_EXCITER&) = delete;
            FB_SRS_EXCITER& operator=(const FB_SRS_EXCITER&) = delete;

            // Release resources and clear outputs.
            void Stop();

            // Instance-local CK runtime state (not IEC pins).
            CK_EXCITER handle = nullptr; // Owned CK instance.
            CK_EXCITER_OUTPUT output = {}; // CK output buffer.
            unsigned count = 0; // Active channel count.
            uint64_t sample = 0; // Sample index.
            float ts = 0; // Cached sample interval [s].
        };

        //----------------------------------------------------------------------------//
        // FUNCTION_BLOCK FB_FRC_CONTROL
        class FB_FRC_CONTROL : public FUNCTION_BLOCK
        {
        public:
            // Construction and resource ownership
            FB_FRC_CONTROL() = default;
            ~FB_FRC_CONTROL()
            {
                Stop();
            }

            // VAR_INPUT
            REAL PV = 0; /*VAR_INPUT*/ // Process value; per-channel for MIMO.
            REAL SV = 0; /*VAR_INPUT*/ // Setpoint.
            REAL Kp = 0; /*VAR_INPUT*/ // Proportional gain.
            REAL Ki = 0; /*VAR_INPUT*/ // Integral gain.
            REAL Kd = 0; /*VAR_INPUT*/ // Derivative gain.
            REAL Kdd = 0; /*VAR_INPUT*/ // Additional derivative gain parameter.
            REAL Tf1 = 0.1f; /*VAR_INPUT*/ // First filter time parameter.
            REAL Tf2 = 0.1f; /*VAR_INPUT*/ // Second filter time parameter.
            REAL Tref = 1; /*VAR_INPUT*/ // Reference time parameter.
            REAL A1 = 0; /*VAR_INPUT*/ // FRC coefficient A1.
            REAL A2 = 0; /*VAR_INPUT*/ // FRC coefficient A2.
            INT Period = 10; /*VAR_INPUT*/ // Controller period (CK API units).
            INT MVLow = 0; /*VAR_INPUT*/ // Raw MV lower limit (0 to 1000).
            INT MVHigh = 0; /*VAR_INPUT*/ // Raw MV upper limit (0 to 1000).

            // VAR_OUTPUT
            REAL MV = 0; /*VAR_OUTPUT*/ // Manipulated value [%].
            DINT Error = 0; /*VAR_OUTPUT*/ // CK API or validation error code.
            BOOL Done = false; /*VAR_OUTPUT*/ // Excitation completion flag; not set by continuous control.

            // VAR_IN_OUT
            INT* Stage = nullptr; /*VAR_IN_OUT*/

            // BASIC METHOD
            void __Init();
            virtual void __Process(INT& Stage_ /*VAR_IN_OUT*/);

        private:
            // Prevent copying of owned CK handles and buffers.
            FB_FRC_CONTROL(const FB_FRC_CONTROL&) = delete;
            FB_FRC_CONTROL& operator=(const FB_FRC_CONTROL&) = delete;

            // Release resources and clear outputs.
            void Stop();

            // Instance-local CK runtime state (not IEC pins).
            CK_CONTROLLER handle = nullptr; // Owned CK instance.
            CK_OUTPUT output = {}; // CK output buffer.
            unsigned count = 0; // Active channel count.
        };

        //----------------------------------------------------------------------------//
        // FUNCTION_BLOCK FB_FRC_UT_CONTROL
        class FB_FRC_UT_CONTROL : public FUNCTION_BLOCK
        {
        public:
            // Construction and resource ownership
            FB_FRC_UT_CONTROL() = default;
            ~FB_FRC_UT_CONTROL()
            {
                Stop();
            }

            // VAR_INPUT
            INT ChannelCount = 1; /*VAR_INPUT*/ // Active channels (1 to 16).
            INT Period = 10; /*VAR_INPUT*/ // Controller period (CK API units).
            INT MVLow = 0; /*VAR_INPUT*/ // Raw MV lower limit (0 to 1000).
            INT MVHigh = 0; /*VAR_INPUT*/ // Raw MV upper limit (0 to 1000).
            ARRAY_1D_OF_<REAL, 0, 15> PV = {}; /*VAR_INPUT*/ // Process value; per-channel for MIMO.
            REAL SV = 0; /*VAR_INPUT*/ // Setpoint.
            REAL AmbientTemp = 25; /*VAR_INPUT*/ // Ambient temperature.
            REAL TrackingTime = 1; /*VAR_INPUT*/ // Tracking time parameter.
            ARRAY_1D_OF_<REAL, 0, 15> Kp = {}; /*VAR_INPUT*/ // Proportional gain.
            ARRAY_1D_OF_<REAL, 0, 15> Ki = {}; /*VAR_INPUT*/ // Integral gain.
            ARRAY_1D_OF_<REAL, 0, 15> Kd = {}; /*VAR_INPUT*/ // Derivative gain.
            ARRAY_1D_OF_<REAL, 0, 15> Kdd = {}; /*VAR_INPUT*/ // Additional derivative gain parameter.
            ARRAY_1D_OF_<REAL, 0, 15> Tf1 = {}; /*VAR_INPUT*/ // First filter time parameter.
            ARRAY_1D_OF_<REAL, 0, 15> Tf2 = {}; /*VAR_INPUT*/ // Second filter time parameter.
            ARRAY_1D_OF_<REAL, 0, 15> Tref = {}; /*VAR_INPUT*/ // Reference time parameter.
            ARRAY_1D_OF_<REAL, 0, 15> A1 = {}; /*VAR_INPUT*/ // FRC coefficient A1.
            ARRAY_1D_OF_<REAL, 0, 15> A2 = {}; /*VAR_INPUT*/ // FRC coefficient A2.
            ARRAY_1D_OF_<BOOL, 0, 15> EnablePrefilter = {}; /*VAR_INPUT*/ // Per-channel prefilter enable.
            ARRAY_1D_OF_<REAL, 0, 255> W1 = {}; /*VAR_INPUT*/ // Coupling matrix W1; active size N*N.
            ARRAY_1D_OF_<REAL, 0, 255> W2 = {}; /*VAR_INPUT*/ // Coupling matrix W2; active size N*N.
            ARRAY_1D_OF_<REAL, 0, 255> W1Inv = {}; /*VAR_INPUT*/ // Inverse matrix W1; active size N*N.

            // VAR_OUTPUT
            ARRAY_1D_OF_<REAL, 0, 15> MV = {}; /*VAR_OUTPUT*/ // Manipulated value [%].
            REAL AveragePV = 0; /*VAR_OUTPUT*/ // Mean PV across active channels.
            REAL DeltaTMax = 0; /*VAR_OUTPUT*/ // Maximum PV minus minimum PV.
            DINT Error = 0; /*VAR_OUTPUT*/ // CK API or validation error code.
            BOOL Done = false; /*VAR_OUTPUT*/ // Excitation completion flag; not set by continuous control.

            // VAR_IN_OUT
            INT* Stage = nullptr; /*VAR_IN_OUT*/

            // BASIC METHOD
            void __Init();
            virtual void __Process(INT& Stage_ /*VAR_IN_OUT*/);

        private:
            // Prevent copying of owned CK handles and buffers.
            FB_FRC_UT_CONTROL(const FB_FRC_UT_CONTROL&) = delete;
            FB_FRC_UT_CONTROL& operator=(const FB_FRC_UT_CONTROL&) = delete;

            // Release resources and clear outputs.
            void Stop();

            // Instance-local CK runtime state (not IEC pins).
            CK_CONTROLLER handle = nullptr; // Owned CK instance.
            CK_OUTPUT output = {}; // CK output buffer.
            unsigned count = 0; // Active channel count.
        };
    }
}
