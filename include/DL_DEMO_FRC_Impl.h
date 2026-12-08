#pragma once
#include "corner_abi/iec_type.h"
#include "cklib/inc/cklib.h"

namespace IEC {
namespace DL_SSM_FRC_CTRL_LIB {
class FB_RELAY_EXCITER : public FUNCTION_BLOCK {
public:
    FB_RELAY_EXCITER() = default;
    ~FB_RELAY_EXCITER() { Stop(); }
    REAL PV=0, SV=0, HighMV=0, LowMV=0, Hysteresis=1, SampleTime=0.1f; /*VAR_INPUT*/
     DINT Cycles=1; /*VAR_INPUT*/
    
    REAL MV=0; /*VAR_OUTPUT*/
    
    DINT Error=0; /*VAR_OUTPUT*/
    BOOL Done=false; /*VAR_OUTPUT*/
    void __Init();
    virtual void __Process(INT& Stage /*VAR_IN_OUT*/);
private:
    FB_RELAY_EXCITER(const FB_RELAY_EXCITER&)=delete;
    FB_RELAY_EXCITER& operator=(const FB_RELAY_EXCITER&)=delete;
    void Stop();
    CK_EXCITER handle=nullptr;
    CK_EXCITER_OUTPUT output={};
    unsigned count=0;
    uint64_t sample=0; float ts=0;
};

class FB_SRS_EXCITER : public FUNCTION_BLOCK {
public:
    FB_SRS_EXCITER() = default;
    ~FB_SRS_EXCITER() { Stop(); }
    INT ChannelCount=1; /*VAR_INPUT*/
     REAL SampleTime=0.1f, TotalTime=0, MinSwitchGap=0; /*VAR_INPUT*/
     DINT Seed=1; /*VAR_INPUT*/
     REAL UBias[16]={}, Amplitude[16]={}, TauSelf[16]={}, SignalMin[16]={}, SignalMax[16]={}; /*VAR_INPUT*/
    
    REAL MV[16]={}; /*VAR_OUTPUT*/
    
    DINT Error=0; /*VAR_OUTPUT*/
    BOOL Done=false; /*VAR_OUTPUT*/
    void __Init();
    virtual void __Process(INT& Stage /*VAR_IN_OUT*/);
private:
    FB_SRS_EXCITER(const FB_SRS_EXCITER&)=delete;
    FB_SRS_EXCITER& operator=(const FB_SRS_EXCITER&)=delete;
    void Stop();
    CK_EXCITER handle=nullptr;
    CK_EXCITER_OUTPUT output={};
    unsigned count=0;
    uint64_t sample=0; float ts=0;
};

class FB_FRC_CONTROL : public FUNCTION_BLOCK {
public:
    FB_FRC_CONTROL() = default;
    ~FB_FRC_CONTROL() { Stop(); }
    REAL PV=0, SV=0, Kp=0, Ki=0, Kd=0, Kdd=0, Tf1=0.1f, Tf2=0.1f, Tref=1, A1=0, A2=0; /*VAR_INPUT*/
     INT Period=10, MVLow=0, MVHigh=0; /*VAR_INPUT*/
    
    REAL MV=0; /*VAR_OUTPUT*/
    
    DINT Error=0; /*VAR_OUTPUT*/
    BOOL Done=false; /*VAR_OUTPUT*/
    void __Init();
    virtual void __Process(INT& Stage /*VAR_IN_OUT*/);
private:
    FB_FRC_CONTROL(const FB_FRC_CONTROL&)=delete;
    FB_FRC_CONTROL& operator=(const FB_FRC_CONTROL&)=delete;
    void Stop();
    CK_CONTROLLER handle=nullptr;
    CK_OUTPUT output={};
    unsigned count=0;
    
};

class FB_FRC_UT_CONTROL : public FUNCTION_BLOCK {
public:
    FB_FRC_UT_CONTROL() = default;
    ~FB_FRC_UT_CONTROL() { Stop(); }
    INT ChannelCount=1, Period=10, MVLow=0, MVHigh=0; /*VAR_INPUT*/
     REAL PV[16]={}, SV=0, AmbientTemp=25, TrackingTime=1; /*VAR_INPUT*/
     REAL Kp[16]={}, Ki[16]={}, Kd[16]={}, Kdd[16]={}, Tf1[16]={}, Tf2[16]={}, Tref[16]={}, A1[16]={}, A2[16]={}; /*VAR_INPUT*/
     BOOL EnablePrefilter[16]={}; /*VAR_INPUT*/
     REAL W1[256]={}, W2[256]={}, W1Inv[256]={}; /*VAR_INPUT*/
    
    REAL MV[16]={}, AveragePV=0, DeltaTMax=0; /*VAR_OUTPUT*/
    
    DINT Error=0; /*VAR_OUTPUT*/
    BOOL Done=false; /*VAR_OUTPUT*/
    void __Init();
    virtual void __Process(INT& Stage /*VAR_IN_OUT*/);
private:
    FB_FRC_UT_CONTROL(const FB_FRC_UT_CONTROL&)=delete;
    FB_FRC_UT_CONTROL& operator=(const FB_FRC_UT_CONTROL&)=delete;
    void Stop();
    CK_CONTROLLER handle=nullptr;
    CK_OUTPUT output={};
    unsigned count=0;
    
};
}
}
