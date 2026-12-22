#include "DL_DEMO_FMU_Impl.h"

using namespace IEC;
using namespace IEC::DL_SSM_CTRL_FMU_LIB;

// V01: validate model parameters; retain V00 diagnostic loopback.
namespace
{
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

    const ModelParameters DefaultParameters =
    {
        {139.734207, 136.297470, 133.572998, 136.821075}, // C
        {0.292769551, 0.321532309, 0.273033500, 0.286427557}, // GEnv0
        {0.0026901816, 0.00320969895, 0.00293778442, 0.00279881922}, // GEnv1
        {0.860476613, 0.835740685, 0.879564524, 0.854905903}, // Eta
        {2.8450986e-10, 3.2176653e-10, 2.7701369e-10, 2.83709473e-10}, // Sigma
        {0.249323860, 0.256132662, 0.197761536, 0.217626929}, // GDiskI
        {0.0, 0.0801221058, 0.0835365951, 1.55661511, 0.235277623, 0.0, 0.136311576, 0.179451242, 0.102308840, 0.0484037511, 0.0, 0.164688990, 1.61563921, 0.113892950, 0.220945463, 0.0}, // GMat
        273.378693, // CDisk
        0.345130414, // GDiskEnv
        964.007446, // CEnv
        2.10035324, // GRoom
    };

    ModelParameters SelectParameters(FB_VIRTUAL_EXTRUDER_FMU& fb)
    {
        if (fb.UseDefaultParameters)
            return DefaultParameters;

        ModelParameters p{};
        for (unsigned i=0; i<4; ++i) p.C[i]=fb.C[i];
        for (unsigned i=0; i<4; ++i) p.GEnv0[i]=fb.GEnv0[i];
        for (unsigned i=0; i<4; ++i) p.GEnv1[i]=fb.GEnv1[i];
        for (unsigned i=0; i<4; ++i) p.Eta[i]=fb.Eta[i];
        for (unsigned i=0; i<4; ++i) p.Sigma[i]=fb.Sigma[i];
        for (unsigned i=0; i<4; ++i) p.GDiskI[i]=fb.GDiskI[i];
        for (unsigned i=0; i<16; ++i) p.GMat[i]=fb.GMat[i];
        p.CDisk=fb.CDisk;
        p.GDiskEnv=fb.GDiskEnv;
        p.CEnv=fb.CEnv;
        p.GRoom=fb.GRoom;
        return p;
    }

    // All external inputs originate as IEC REAL (float).
    // Explicit comparisons reject NaN and infinity without math library calls.
    bool Nonnegative(double v)
    {
        return v >= 0.0 && v <= 3.4028234663852886e38;
    }

    bool Positive(double v)
    {
        return v > 0.0 && Nonnegative(v);
    }

    bool ValidateParameters(const ModelParameters& p)
    {
        if (!Positive(p.CDisk) || !Positive(p.CEnv) ||
            !Nonnegative(p.GDiskEnv) || !Nonnegative(p.GRoom))
            return false;

        for (INT i = 0; i < 4; ++i)
        {
            if (!Positive(p.C[i]) || !Nonnegative(p.GEnv0[i]) ||
                !Nonnegative(p.GEnv1[i]) || !Nonnegative(p.Eta[i]) ||
                !Nonnegative(p.Sigma[i]) || !Nonnegative(p.GDiskI[i]))
                return false;
        }
        for (INT i = 0; i < 16; ++i)
        {
            if (!Nonnegative(p.GMat[i]))
                return false;
        }
        return true;
    }
}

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
        {
            Error = 0;
            Ready = false;
            SimulationTime = 0;
            const ModelParameters parameters = SelectParameters(*this);
            if (!ValidateParameters(parameters))
            {
                Error = 100;
                Stage_ = 4;
                break;
            }
            for (INT i = 0; i < 4; ++i)
            {
                PV[i] = InitialTemperature[i];
            }
            DiskTemperature = AmbientTemperature;
            EnvironmentTemperature = AmbientTemperature;
            Stage_ = 2;
            break;
        }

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
