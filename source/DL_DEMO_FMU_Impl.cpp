#include "DL_DEMO_FMU_Impl.h"
#include "fmi/fmi2FunctionTypes.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <regex>
#include <map>
#include <string>
#include <stdexcept>
#include <atomic>
#include <limits>
#if defined(__linux__)
#include <dlfcn.h>
#endif

#ifndef FMU_DEFAULT_ROOT
#define FMU_DEFAULT_ROOT "/opt/virtualExtruderPinnFMU"
#endif

using namespace IEC::DL_SSM_CTRL_FMU_LIB;
using IEC::REAL;
using IEC::INT;

namespace
{
    enum ErrorCode { InvalidInput=100, LoadError=101, MetadataError=102,
                     InstantiateError=103, InvalidStage=104, UnsupportedPlatform=105,
                     InternalError=106, InvalidOutput=107 };
    struct Failure { int code; };
    void require(bool ok, int code) { if (!ok) throw Failure{code}; }
    void check(fmi2Status s) { if (s != fmi2OK) throw Failure{200+int(s)}; }
    void logger(fmi2ComponentEnvironment, fmi2String, fmi2Status status,
                fmi2String, fmi2String message, ...)
    {
        if (status >= fmi2Error && message) std::fprintf(stderr, "FMU: %s\n", message);
    }
    std::string attr(const std::string& s, const char* key)
    {
        std::smatch m;
        require(std::regex_search(s,m,std::regex(std::string(key)+"=\"([^\"]*)\"")),MetadataError);
        return m[1].str();
    }
    std::string indexed(const char* name, unsigned i)
    { return std::string(name)+"["+std::to_string(i+1)+"]"; }
    std::string uri(const std::string& path)
    {
        const char* hex="0123456789ABCDEF";
        std::string out="file://";
        for (unsigned char c : path)
        {
            if ((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||
                c=='/'||c=='-'||c=='_'||c=='.'||c=='~') out+=char(c);
            else { out+='%'; out+=hex[c>>4]; out+=hex[c&15]; }
        }
        return out;
    }
    // Stage 1 parameter snapshot; never modifies IEC VAR_INPUT members.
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

    ModelParameters SelectParameters(const FB_VIRTUAL_EXTRUDER_FMU& fb)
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

    void ValidateParameters(const ModelParameters& p)
    {
        const auto positive=[](double v) { return std::isfinite(v)&&v>0; };
        const auto nonnegative=[](double v) { return std::isfinite(v)&&v>=0; };
        require(positive(p.CDisk)&&positive(p.CEnv)&&nonnegative(p.GDiskEnv)&&nonnegative(p.GRoom),InvalidInput);
        for (unsigned i=0;i<4;++i)
            require(positive(p.C[i])&&nonnegative(p.GEnv0[i])&&nonnegative(p.GEnv1[i])&&
                    nonnegative(p.Eta[i])&&nonnegative(p.Sigma[i])&&nonnegative(p.GDiskI[i]),InvalidInput);
        for (double v:p.GMat) require(nonnegative(v),InvalidInput);
    }

    std::atomic<unsigned long> instanceId{0};
}

struct FB_VIRTUAL_EXTRUDER_FMU::Context
{
    void* library=nullptr;
    fmi2Component component=nullptr;
    fmi2CallbackFunctions callbacks{logger,std::calloc,std::free,nullptr,nullptr};
    fmi2GetVersionTYPE* getVersion=nullptr;
    fmi2GetTypesPlatformTYPE* getTypesPlatform=nullptr;
    fmi2InstantiateTYPE* instantiate=nullptr;
    fmi2FreeInstanceTYPE* freeInstance=nullptr;
    fmi2SetupExperimentTYPE* setup=nullptr;
    fmi2EnterInitializationModeTYPE* enter=nullptr;
    fmi2ExitInitializationModeTYPE* exitInit=nullptr;
    fmi2SetRealTYPE* setReal=nullptr;
    fmi2GetRealTYPE* getReal=nullptr;
    fmi2DoStepTYPE* doStep=nullptr;
    fmi2TerminateTYPE* terminate=nullptr;
    std::map<std::string,fmi2ValueReference> refs;
    fmi2ValueReference mv[4]={}, outputs[6]={};
    std::string name, resource, guid;
    double time=0, dt=0;
    bool initialized=false;
    ~Context()
    {
        if (component && initialized && terminate) terminate(component);
        if (component && freeInstance) freeInstance(component);
#if defined(__linux__)
        if (library) dlclose(library);
#endif
    }
    fmi2ValueReference ref(const std::string& key)
    {
        auto it=refs.find(key);
        require(it!=refs.end(),MetadataError);
        return it->second;
    }
    void set(const std::string& key,double value)
    {
        require(std::isfinite(value),InvalidInput);
        const auto vr=ref(key);
        check(setReal(component,&vr,1,&value));
    }
    void load()
    {
#if defined(__linux__)
        const char* env=std::getenv("VIRTUAL_EXTRUDER_FMU_ROOT");
        const std::string root=(env&&*env)?env:FMU_DEFAULT_ROOT;
        require(!root.empty()&&root[0]=='/',LoadError);
        std::ifstream f(root+"/modelDescription.xml");
        if (!f) { std::fprintf(stderr,"FMU cannot read %s/modelDescription.xml\n",root.c_str()); throw Failure{LoadError}; }
        std::ostringstream ss; ss<<f.rdbuf();
        const std::string xml=ss.str();
        std::smatch m;
        require(std::regex_search(xml,m,std::regex("<fmiModelDescription[^>]*>")),MetadataError);
        require(attr(m.str(),"fmiVersion")=="2.0",MetadataError);
        guid=attr(m.str(),"guid");
        require(std::regex_search(xml,m,std::regex("<CoSimulation[^>]*>")),MetadataError);
        const std::string model=attr(m.str(),"modelIdentifier");
        require(std::regex_match(model,std::regex("[A-Za-z_][A-Za-z0-9_]*")),MetadataError);
        const std::regex variable("<ScalarVariable\\s[^>]*>");
        for(auto it=std::sregex_iterator(xml.begin(),xml.end(),variable);
            it!=std::sregex_iterator();++it)
        {
            const auto n=std::stoul(attr(it->str(),"valueReference"));
            require(n<=std::numeric_limits<fmi2ValueReference>::max(),MetadataError);
            refs.emplace(attr(it->str(),"name"),static_cast<fmi2ValueReference>(n));
        }
        for(unsigned i=0;i<4;++i)
        {
            mv[i]=ref(indexed("mv",i));
            outputs[i]=ref(indexed("temperature",i));
        }
        outputs[4]=ref("disk_temperature");
        outputs[5]=ref("environment_temperature");
        library=dlopen((root+"/binaries/linux64/"+model+".so").c_str(),RTLD_NOW|RTLD_LOCAL);
        if (!library)
        {
            const char* error=dlerror();
            std::fprintf(stderr,"FMU dlopen %s: %s\n", (root+"/binaries/linux64/"+model+".so").c_str(),error?error:"unknown error");
            throw Failure{LoadError};
        }
#define LOAD(member,suffix) do { dlerror(); member=reinterpret_cast<decltype(member)>(dlsym(library,"fmi2" #suffix)); const char* error=dlerror(); if(error || !member) { std::fprintf(stderr,"FMU symbol fmi2" #suffix ": %s\n",error?error:"missing"); throw Failure{LoadError}; } } while(0)
        LOAD(getVersion,GetVersion);
        LOAD(getTypesPlatform,GetTypesPlatform);
        LOAD(instantiate,Instantiate);
        LOAD(freeInstance,FreeInstance);
        LOAD(setup,SetupExperiment);
        LOAD(enter,EnterInitializationMode);
        LOAD(exitInit,ExitInitializationMode);
        LOAD(setReal,SetReal);
        LOAD(getReal,GetReal);
        LOAD(doStep,DoStep);
        LOAD(terminate,Terminate);
#undef LOAD
        const char* version=getVersion();
        const char* platform=getTypesPlatform();
        if (!version || std::string(version)!="2.0" || !platform || std::string(platform)!=fmi2TypesPlatform)
        {
            std::fprintf(stderr,"FMU incompatible version/platform: %s / %s\n",version?version:"null",platform?platform:"null");
            throw Failure{108};
        }
        name="virtual_extruder_"+std::to_string(++instanceId);
        resource=uri(root+"/resources");
        component=instantiate(name.c_str(),fmi2CoSimulation,guid.c_str(),
                              resource.c_str(),&callbacks,fmi2False,fmi2False);
        if (!component) { std::fprintf(stderr,"FMU instantiate failed: %s\n",guid.c_str()); throw Failure{InstantiateError}; }
#else
        throw Failure{UnsupportedPlatform};
#endif
    }
    void configure(const FB_VIRTUAL_EXTRUDER_FMU& fb, const ModelParameters& p)
    {
        for(unsigned i=0;i<4;++i)
        {
            set(indexed("C",i),p.C[i]);
            set(indexed("G_env0",i),p.GEnv0[i]);
            set(indexed("G_env1",i),p.GEnv1[i]);
            set(indexed("eta",i),p.Eta[i]);
            set(indexed("sigma",i),p.Sigma[i]);
            set(indexed("G_disk_i",i),p.GDiskI[i]);
            for(unsigned j=0;j<4;++j)
                set("G_mat["+std::to_string(i+1)+","+std::to_string(j+1)+"]",p.GMat[i*4+j]);
            set(indexed("initial_temperature",i),fb.InitialTemperature[i]);
        }
        set("C_disk",p.CDisk);
        set("G_disk_env",p.GDiskEnv);
        set("C_env",p.CEnv);
        set("G_room",p.GRoom);
        set("ambient_temperature",fb.AmbientTemperature);
        const double zero[4]={};
        check(setReal(component,mv,4,zero));
    }
};

FB_VIRTUAL_EXTRUDER_FMU::~FB_VIRTUAL_EXTRUDER_FMU() { Stop(); }

void FB_VIRTUAL_EXTRUDER_FMU::Stop()
{
    Ready=false;
    delete context;
    context=nullptr;
}

void FB_VIRTUAL_EXTRUDER_FMU::__Init()
{
    Stop();
    Stage=nullptr;
    Error=0;
    SimulationTime=0;
    DiskTemperature=EnvironmentTemperature=0;
    for(unsigned i=0;i<4;++i) PV[i]=0;
}

void FB_VIRTUAL_EXTRUDER_FMU::ReadOutputs()
{
    double values[6]={};
    check(context->getReal(context->component,context->outputs,6,values));
    for(double v:values)
        require(std::isfinite(v)&&std::abs(v)<=std::numeric_limits<REAL>::max(),InvalidOutput);
    for(unsigned i=0;i<4;++i) PV[i]=static_cast<REAL>(values[i]);
    DiskTemperature=static_cast<REAL>(values[4]);
    EnvironmentTemperature=static_cast<REAL>(values[5]);
}

void FB_VIRTUAL_EXTRUDER_FMU::__Process(INT& Stage_)
{
    Stage=&Stage_;
    try
    {
        switch(Stage_)
        {
        case 0:
            Stop();
            return;
        case 1:
        {
            Stop();
            Error=0;
            SimulationTime=0;
            require(std::isfinite(SampleTime)&&SampleTime>0&&std::isfinite(AmbientTemperature),InvalidInput);
            for(unsigned i=0;i<4;++i) require(std::isfinite(InitialTemperature[i]),InvalidInput);
            const ModelParameters parameters=SelectParameters(*this);
            ValidateParameters(parameters);
            context=new Context();
            context->dt=SampleTime;
            context->load();
            context->configure(*this,parameters);
            Stage_=2;
            return;
        }
        case 2:
            require(context&&!context->initialized,InvalidStage);
            check(context->setup(context->component,fmi2False,0,0,fmi2False,0));
            check(context->enter(context->component));
            check(context->exitInit(context->component));
            context->initialized=true;
            ReadOutputs();
            Ready=true;
            Stage_=3;
            return;
        case 3:
        {
            require(context&&context->initialized,InvalidStage);
            double values[4];
            for(unsigned i=0;i<4;++i)
            {
                require(std::isfinite(MV[i])&&MV[i]>=0&&MV[i]<=100,InvalidInput);
                values[i]=MV[i];
            }
            check(context->setReal(context->component,context->mv,4,values));
            check(context->doStep(context->component,context->time,context->dt,fmi2True));
            context->time+=context->dt;
            ReadOutputs();
            SimulationTime=static_cast<REAL>(context->time);
            return;
        }
        case 4:
            if(context&&context->initialized)
            {
                context->initialized=false;
                check(context->terminate(context->component));
            }
            Stop();
            Stage_=0;
            return;
        default:
            throw Failure{InvalidStage};
        }
    }
    catch(const Failure& e) { Error=e.code; Stop(); Stage_=4; }
    catch(...) { Error=InternalError; Stop(); Stage_=4; }
}
