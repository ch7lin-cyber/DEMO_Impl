#pragma once
#include "corner_abi/iec_type.h"

namespace IEC
{
namespace DL_SSM_CTRL_FMU_LIB
{
    // FUNCTION_BLOCK FB_VIRTUAL_EXTRUDER_FMU
    class FB_VIRTUAL_EXTRUDER_FMU : public FUNCTION_BLOCK
    {
    public:
        FB_VIRTUAL_EXTRUDER_FMU() = default;
        ~FB_VIRTUAL_EXTRUDER_FMU();
        REAL MV[4] = {}; /*VAR_INPUT*/ // percent, 0..100
        REAL InitialTemperature[4] = {}; /*VAR_INPUT*/
        REAL AmbientTemperature = 25; /*VAR_INPUT*/
        REAL SampleTime = 0.1f; /*VAR_INPUT*/ // seconds, latched at Stage 1
        BOOL UseDefaultParameters = true; /*VAR_INPUT*/
        REAL C[4] = {}; /*VAR_INPUT*/
        REAL GEnv0[4] = {}; /*VAR_INPUT*/
        REAL GEnv1[4] = {}; /*VAR_INPUT*/
        REAL Eta[4] = {}; /*VAR_INPUT*/
        REAL Sigma[4] = {}; /*VAR_INPUT*/
        REAL GDiskI[4] = {}; /*VAR_INPUT*/
        REAL GMat[16] = {}; /*VAR_INPUT*/
        REAL CDisk = {}; /*VAR_INPUT*/
        REAL GDiskEnv = {}; /*VAR_INPUT*/
        REAL CEnv = {}; /*VAR_INPUT*/
        REAL GRoom = {}; /*VAR_INPUT*/
        REAL PV[4] = {}; /*VAR_OUTPUT*/
        REAL DiskTemperature = 0; /*VAR_OUTPUT*/
        REAL EnvironmentTemperature = 0; /*VAR_OUTPUT*/
        REAL SimulationTime = 0; /*VAR_OUTPUT*/
        DINT Error = 0; /*VAR_OUTPUT*/
        BOOL Ready = false; /*VAR_OUTPUT*/
        INT* Stage = nullptr; /*VAR_IN_OUT*/

        void __Init();
        virtual void __Process(INT& Stage_ /*VAR_IN_OUT*/);
    private:
        FB_VIRTUAL_EXTRUDER_FMU(const FB_VIRTUAL_EXTRUDER_FMU&) = delete;
        FB_VIRTUAL_EXTRUDER_FMU& operator=(const FB_VIRTUAL_EXTRUDER_FMU&) = delete;
        struct Context;
        Context* context = nullptr;
        void Stop();
        void ReadOutputs();
    };
}
}
