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
        REAL SampleTime = 0.1f; /*VAR_INPUT*/ // seconds, V00 test increment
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
        struct ModelParameters
        {
            double C[4];
            double GEnv0[4];
            double GEnv1[4];
            double Eta[4];
            double Sigma[4];
            double GDiskI[4];
            double GMat[16];
            double CDisk;
            double GDiskEnv;
            double CEnv;
            double GRoom;
        };

        struct Context
        {
            ModelParameters parameters;
            double time;
            double dt;
            bool configured;
            void* fmuHandle;
        };

        FB_VIRTUAL_EXTRUDER_FMU(const FB_VIRTUAL_EXTRUDER_FMU&) = delete;
        FB_VIRTUAL_EXTRUDER_FMU& operator=(const FB_VIRTUAL_EXTRUDER_FMU&) = delete;

        Context* context = nullptr;
        void ReleaseContext();
        void SelectParameters();
        bool ValidateParameters() const;
    };
}
}
