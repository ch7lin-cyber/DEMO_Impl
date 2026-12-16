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
        REAL InitialTemperature[4] = {25,25,25,25}; /*VAR_INPUT*/
        REAL AmbientTemperature = 25; /*VAR_INPUT*/
        REAL SampleTime = 0.1f; /*VAR_INPUT*/ // seconds, latched at Stage 1
        REAL C[4] = {139.734207f, 136.297470f, 133.572998f, 136.821075f}; /*VAR_INPUT*/
        REAL GEnv0[4] = {0.292769551f, 0.321532309f, 0.273033500f, 0.286427557f}; /*VAR_INPUT*/
        REAL GEnv1[4] = {0.0026901816f, 0.00320969895f, 0.00293778442f, 0.00279881922f}; /*VAR_INPUT*/
        REAL Eta[4] = {0.860476613f, 0.835740685f, 0.879564524f, 0.854905903f}; /*VAR_INPUT*/
        REAL Sigma[4] = {2.8450986e-10f, 3.2176653e-10f, 2.7701369e-10f, 2.83709473e-10f}; /*VAR_INPUT*/
        REAL GDiskI[4] = {0.249323860f, 0.256132662f, 0.197761536f, 0.217626929f}; /*VAR_INPUT*/
        REAL GMat[16] = {0.0f, 0.0801221058f, 0.0835365951f, 1.55661511f, 0.235277623f, 0.0f, 0.136311576f, 0.179451242f, 0.102308840f, 0.0484037511f, 0.0f, 0.164688990f, 1.61563921f, 0.113892950f, 0.220945463f, 0.0f}; /*VAR_INPUT*/
        REAL CDisk = 273.378693f; /*VAR_INPUT*/
        REAL GDiskEnv = 0.345130414f; /*VAR_INPUT*/
        REAL CEnv = 964.007446f; /*VAR_INPUT*/
        REAL GRoom = 2.10035324f; /*VAR_INPUT*/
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
