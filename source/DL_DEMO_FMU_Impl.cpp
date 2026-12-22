#include "DL_DEMO_FMU_Impl.h"
#include <new>
#include <dlfcn.h>

using namespace IEC;
using namespace IEC::DL_SSM_CTRL_FMU_LIB;

// V04.2: load external FMU shared object; retain diagnostic loopback.
namespace
{
    const char FMU_LIBRARY_PATH[] = "/opt/virtualExtruderPinnFMU/binaries/linux64/virtualExtruderPinnFMU_fmi2.so";

    // Retain the validated V04.1 process loader probe.
    DINT ProbeDynamicLoader()
    {
        dlerror();
        void* handle = dlopen(nullptr, RTLD_NOW);
        if (handle == nullptr)
        {
            return 110;
        }

        dlerror();
        void* symbol = dlsym(handle, "dlopen");
        const char* lookupError = dlerror();
        const bool found = (lookupError == nullptr && symbol != nullptr);

        if (dlclose(handle) != 0)
        {
            return 112;
        }
        return found ? 0 : 111;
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

}

void FB_VIRTUAL_EXTRUDER_FMU::SelectParameters()
    {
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

    ModelParameters& p = context->parameters;
    if (UseDefaultParameters)
    {
        p = DefaultParameters;
        return;
    }
        for (unsigned i=0; i<4; ++i) p.C[i]=C[i];
        for (unsigned i=0; i<4; ++i) p.GEnv0[i]=GEnv0[i];
        for (unsigned i=0; i<4; ++i) p.GEnv1[i]=GEnv1[i];
        for (unsigned i=0; i<4; ++i) p.Eta[i]=Eta[i];
        for (unsigned i=0; i<4; ++i) p.Sigma[i]=Sigma[i];
        for (unsigned i=0; i<4; ++i) p.GDiskI[i]=GDiskI[i];
        for (unsigned i=0; i<16; ++i) p.GMat[i]=GMat[i];
        p.CDisk=CDisk;
        p.GDiskEnv=GDiskEnv;
        p.CEnv=CEnv;
        p.GRoom=GRoom;
    }


bool FB_VIRTUAL_EXTRUDER_FMU::ValidateParameters() const
{
        const ModelParameters& p = context->parameters;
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

FB_VIRTUAL_EXTRUDER_FMU::~FB_VIRTUAL_EXTRUDER_FMU()
{
    ReleaseContext();
}

void FB_VIRTUAL_EXTRUDER_FMU::ReleaseContext()
{
    if (context != nullptr && context->fmuHandle != nullptr)
    {
        if (dlclose(context->fmuHandle) != 0)
        {
            Error = 114;
        }
        context->fmuHandle = nullptr;
    }
    delete context;
    context = nullptr;
}

void FB_VIRTUAL_EXTRUDER_FMU::__Init()
{
    ReleaseContext();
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
            ReleaseContext();
            Ready = false;
            break;

        case 1:
        {
            Error = 0;
            Ready = false;
            SimulationTime = 0;
            ReleaseContext();
            if (Error != 0)
            {
                Stage_ = 4;
                break;
            }
            context = new (std::nothrow) Context{};
            if (context == nullptr)
            {
                Error = 106;
                Stage_ = 4;
                break;
            }
            SelectParameters();
            context->dt = SampleTime;
            if (!ValidateParameters() || !Positive(context->dt))
            {
                ReleaseContext();
                Error = 100;
                Stage_ = 4;
                break;
            }
            Error = ProbeDynamicLoader();
            if (Error != 0)
            {
                ReleaseContext();
                Stage_ = 4;
                break;
            }
            dlerror();
            context->fmuHandle = dlopen(FMU_LIBRARY_PATH, RTLD_NOW | RTLD_LOCAL);
            if (context->fmuHandle == nullptr)
            {
                Error = 113;
                ReleaseContext();
                Stage_ = 4;
                break;
            }
            for (INT i = 0; i < 4; ++i)
            {
                PV[i] = InitialTemperature[i];
            }
            DiskTemperature = AmbientTemperature;
            EnvironmentTemperature = AmbientTemperature;
            context->configured = true;
            Stage_ = 2;
            break;
        }

        case 2:
            if (context == nullptr || context->fmuHandle == nullptr || !context->configured)
            {
                Error = 104;
                Stage_ = 4;
                break;
            }
            Ready = true;
            Stage_ = 3;
            break;

        case 3:
            if (!Ready || context == nullptr || context->fmuHandle == nullptr || !context->configured)
            {
                Error = 104;
                Stage_ = 4;
                break;
            }
            for (INT i = 0; i < 4; ++i)
            {
                PV[i] = MV[i];
            }
            context->time += context->dt;
            SimulationTime = static_cast<REAL>(context->time);
            break;

        case 4:
            ReleaseContext();
            Ready = false;
            Stage_ = 0;
            break;

        default:
            ReleaseContext();
            Error = 104;
            Ready = false;
            Stage_ = 4;
            break;
    }
}
