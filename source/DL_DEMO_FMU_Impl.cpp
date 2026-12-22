#include "DL_DEMO_FMU_Impl.h"

using namespace IEC;
using namespace IEC::DL_SSM_CTRL_FMU_LIB;

// V00: diagnostic loopback only; no thermal simulation or FMI calls.
void FB_VIRTUAL_EXTRUDER_FMU::__Init()
{
    Stage = nullptr;
    Error = 0;
    Ready = false;
    SimulationTime = 0;
    DiskTemperature = 0;
    EnvironmentTemperature = 0;
    for (INT i = 0; i < 4; ++i)
    {
        PV[i] = 0;
    }
}

void FB_VIRTUAL_EXTRUDER_FMU::__Process(INT& Stage_)
{
    Stage = &Stage_;

    switch (Stage_)
    {
        case 0:
            Ready = false;
            break;

        case 1:
            Error = 0;
            Ready = false;
            SimulationTime = 0;
            for (INT i = 0; i < 4; ++i)
            {
                PV[i] = InitialTemperature[i];
            }
            DiskTemperature = AmbientTemperature;
            EnvironmentTemperature = AmbientTemperature;
            Stage_ = 2;
            break;

        case 2:
            Ready = true;
            Stage_ = 3;
            break;

        case 3:
            if (!Ready)
            {
                Error = 104;
                Stage_ = 4;
                break;
            }
            for (INT i = 0; i < 4; ++i)
            {
                PV[i] = MV[i];
            }
            SimulationTime += SampleTime;
            break;

        case 4:
            Ready = false;
            Stage_ = 0;
            break;

        default:
            Error = 104;
            Ready = false;
            Stage_ = 4;
            break;
    }
}
