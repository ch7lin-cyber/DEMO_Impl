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
        ARRAY_1D_OF_<REAL, 0, 3> MV = {}; /*VAR_INPUT*/ // percent, 0..100
        ARRAY_1D_OF_<REAL, 0, 3> InitialTemperature = {}; /*VAR_INPUT*/
        REAL AmbientTemperature = 25; /*VAR_INPUT*/
        REAL SampleTime = 0.1f; /*VAR_INPUT*/ // seconds, latched at Stage 1
        BOOL UseDefaultParameters = true; /*VAR_INPUT*/
        ARRAY_1D_OF_<REAL, 0, 3> C = {}; /*VAR_INPUT*/
        ARRAY_1D_OF_<REAL, 0, 3> GEnv0 = {}; /*VAR_INPUT*/
        ARRAY_1D_OF_<REAL, 0, 3> GEnv1 = {}; /*VAR_INPUT*/
        ARRAY_1D_OF_<REAL, 0, 3> Eta = {}; /*VAR_INPUT*/
        ARRAY_1D_OF_<REAL, 0, 3> Sigma = {}; /*VAR_INPUT*/
        ARRAY_1D_OF_<REAL, 0, 3> GDiskI = {}; /*VAR_INPUT*/
        ARRAY_1D_OF_<REAL, 0, 15> GMat = {}; /*VAR_INPUT*/
        REAL CDisk = {}; /*VAR_INPUT*/
        REAL GDiskEnv = {}; /*VAR_INPUT*/
        REAL CEnv = {}; /*VAR_INPUT*/
        REAL GRoom = {}; /*VAR_INPUT*/
        ARRAY_1D_OF_<REAL, 0, 3> PV = {}; /*VAR_OUTPUT*/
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
