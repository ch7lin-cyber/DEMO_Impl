#include <dlfcn.h>
#include <fmi/fmi2FunctionTypes.h>

#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

// Trained values from resources/202612021545_thermal_params.json.
// These 44 values are explicitly written to the FMU before initialization.
// Edit them here to try another identified four-channel physical model.
static constexpr std::array<double, 4> kC{139.734207, 136.297470, 133.572998, 136.821075};
static constexpr std::array<double, 4> kGEnv0{0.292769551, 0.321532309, 0.273033500, 0.286427557};
static constexpr std::array<double, 4> kGEnv1{0.0026901816, 0.00320969895, 0.00293778442, 0.00279881922};
static constexpr std::array<double, 4> kEta{0.860476613, 0.835740685, 0.879564524, 0.854905903};
static constexpr std::array<double, 4> kSigma{2.8450986e-10, 3.2176653e-10, 2.7701369e-10, 2.83709473e-10};
static constexpr std::array<double, 4> kGDiskI{0.249323860, 0.256132662, 0.197761536, 0.217626929};
static constexpr std::array<std::array<double, 4>, 4> kGMat{{
    {{0.0, 0.0801221058, 0.0835365951, 1.55661511}},
    {{0.235277623, 0.0, 0.136311576, 0.179451242}},
    {{0.102308840, 0.0484037511, 0.0, 0.164688990}},
    {{1.61563921, 0.113892950, 0.220945463, 0.0}},
}};
static constexpr double kCDisk = 273.378693;
static constexpr double kGDiskEnv = 0.345130414;
static constexpr double kCEnv = 964.007446;
static constexpr double kGRoom = 2.10035324;
static constexpr double kAmbient = 25.0;
static constexpr std::array<double, 4> kInitialTemperature{25.0, 25.0, 25.0, 25.0};
static constexpr std::array<double, 4> kMvPercent{100.0, 0.0, 0.0, 0.0};
static constexpr double kStepSeconds = 0.1;
static constexpr int kSteps = 10;

static void require_ok(bool ok, const std::string &message) {
    if (!ok) throw std::runtime_error(message);
}

static void logger(fmi2ComponentEnvironment, fmi2String, fmi2Status status,
                   fmi2String, fmi2String message, ...) {
    if (status >= fmi2Error) std::fprintf(stderr, "FMU: %s\n", message);
}

static void check_status(fmi2Status status, const std::string &operation) {
    require_ok(status == fmi2OK, std::string(operation) + " failed with FMI status " +
        std::to_string(static_cast<int>(status)));
}

static std::string read_file(const fs::path &path) {
    std::ifstream file(path);
    require_ok(static_cast<bool>(file), "Cannot read " + path.string());
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

static std::string xml_attribute(const std::string &element, const char *name) {
    std::smatch match;
    const std::regex expression(std::string(name) + "=\"([^\"]*)\"");
    require_ok(std::regex_search(element, match, expression),
               std::string("Missing XML attribute: ") + name);
    return match[1].str();
}

struct FmuApi {
    void *library = nullptr;
    fmi2Component component = nullptr;
    // fmu4cpp keeps a pointer to this structure in its logger.  It must
    // outlive the FMU component, so it cannot be a local in the constructor.
    fmi2CallbackFunctions callbacks{logger, std::calloc, std::free, nullptr, nullptr};
    fmi2InstantiateTYPE *instantiate = nullptr;
    fmi2FreeInstanceTYPE *free_instance = nullptr;
    fmi2SetupExperimentTYPE *setup_experiment = nullptr;
    fmi2EnterInitializationModeTYPE *enter_initialization = nullptr;
    fmi2ExitInitializationModeTYPE *exit_initialization = nullptr;
    fmi2SetRealTYPE *set_real = nullptr;
    fmi2GetRealTYPE *get_real = nullptr;
    fmi2DoStepTYPE *do_step = nullptr;
    fmi2TerminateTYPE *terminate = nullptr;
    std::map<std::string, fmi2ValueReference> references;
    bool initialized = false;

    explicit FmuApi(const fs::path &root) {
        try {
        std::fprintf(stderr, "[arm_fmu_test] root=%s\n", root.c_str());
        std::fflush(stderr);
        const std::string xml = read_file(root / "modelDescription.xml");
        std::fprintf(stderr, "[arm_fmu_test] modelDescription.xml loaded\n");
        std::fflush(stderr);
        std::smatch model;
        require_ok(std::regex_search(xml, model,
            std::regex("<CoSimulation[^>]*>")), "FMU has no FMI 2 CoSimulation section");
        const std::string model_identifier = xml_attribute(model.str(), "modelIdentifier");
        require_ok(std::regex_search(xml, model,
            std::regex("<fmiModelDescription[^>]*>")), "FMU model description is missing");
        const std::string guid = xml_attribute(model.str(), "guid");

        const std::regex variable("<ScalarVariable\\s[^>]*>");
        for (auto it = std::sregex_iterator(xml.begin(), xml.end(), variable);
             it != std::sregex_iterator(); ++it) {
            references.emplace(xml_attribute(it->str(), "name"),
                static_cast<fmi2ValueReference>(std::stoul(xml_attribute(it->str(), "valueReference"))));
        }
        const fs::path binary = root / "binaries" / "linux64" /
            (model_identifier + ".so");
        std::fprintf(stderr, "[arm_fmu_test] loading %s\n", binary.c_str());
        std::fflush(stderr);
        library = dlopen(binary.c_str(), RTLD_NOW | RTLD_LOCAL);
        if (library == nullptr) {
            const char *error = dlerror();
            throw std::runtime_error(std::string("Cannot load ") + binary.string() +
                ": " + (error != nullptr ? error : "unknown dlopen error"));
        }
        std::fprintf(stderr, "[arm_fmu_test] shared library loaded\n");
        std::fflush(stderr);
#define LOAD_FMI(member, suffix) do { \
    member = reinterpret_cast<decltype(member)>(dlsym(library, "fmi2" #suffix)); \
    require_ok(member != nullptr, "Missing FMI symbol fmi2" #suffix); \
} while (0)
        LOAD_FMI(instantiate, Instantiate);
        LOAD_FMI(free_instance, FreeInstance);
        LOAD_FMI(setup_experiment, SetupExperiment);
        LOAD_FMI(enter_initialization, EnterInitializationMode);
        LOAD_FMI(exit_initialization, ExitInitializationMode);
        LOAD_FMI(set_real, SetReal);
        LOAD_FMI(get_real, GetReal);
        LOAD_FMI(do_step, DoStep);
        LOAD_FMI(terminate, Terminate);
#undef LOAD_FMI
        const std::string resource_location = "file://" + root.string() + "/resources";
        std::fprintf(stderr, "[arm_fmu_test] instantiate guid=%s resources=%s\n",
                     guid.c_str(), resource_location.c_str());
        std::fflush(stderr);
        component = instantiate("arm_pinn_test", fmi2CoSimulation, guid.c_str(),
                                resource_location.c_str(),
                                &callbacks, fmi2False, fmi2False);
        std::fprintf(stderr, "[arm_fmu_test] instantiate returned\n");
        std::fflush(stderr);
        require_ok(component != nullptr, "fmi2Instantiate failed");
        } catch (...) {
            if (component != nullptr && free_instance != nullptr) free_instance(component);
            if (library != nullptr) dlclose(library);
            throw;
        }
    }

    ~FmuApi() {
        if (component != nullptr && initialized) terminate(component);
        if (component != nullptr) free_instance(component);
        if (library != nullptr) dlclose(library);
    }

    FmuApi(const FmuApi &) = delete;
    FmuApi &operator=(const FmuApi &) = delete;

    void set(const std::string &name, double value) {
        const auto it = references.find(name);
        require_ok(it != references.end(), "FMU variable not found: " + name);
        check_status(set_real(component, &it->second, 1, &value), "fmi2SetReal(" + name + ")");
    }

    double get(const std::string &name) {
        const auto it = references.find(name);
        require_ok(it != references.end(), "FMU variable not found: " + name);
        double value = 0.0;
        check_status(get_real(component, &it->second, 1, &value), "fmi2GetReal(" + name + ")");
        return value;
    }


    void initialize() {
        check_status(setup_experiment(component, fmi2False, 0.0,
                                      0.0, fmi2False, 0.0), "fmi2SetupExperiment");
        check_status(enter_initialization(component), "fmi2EnterInitializationMode");
        check_status(exit_initialization(component), "fmi2ExitInitializationMode");
        initialized = true;
    }

    void step(double time, double duration) {
        require_ok(initialized, "FMU is not initialized");
        check_status(do_step(component, time, duration, fmi2True), "fmi2DoStep");
    }

    void finish() {
        if (initialized) {
            initialized = false;
            check_status(terminate(component), "fmi2Terminate");
        }
    }
};

static void set_physical_parameters(FmuApi &fmu) {
    const auto set_channels = [&fmu](const char *name, const std::array<double, 4> &values) {
        for (std::size_t i = 0; i < values.size(); ++i)
            fmu.set(std::string(name) + "[" + std::to_string(i + 1) + "]", values[i]);
    };
    set_channels("C", kC);
    set_channels("G_env0", kGEnv0);
    set_channels("G_env1", kGEnv1);
    set_channels("eta", kEta);
    set_channels("sigma", kSigma);
    set_channels("G_disk_i", kGDiskI);
    for (std::size_t i = 0; i < kGMat.size(); ++i)
        for (std::size_t j = 0; j < kGMat[i].size(); ++j)
            fmu.set("G_mat[" + std::to_string(i + 1) + "," +
                    std::to_string(j + 1) + "]", kGMat[i][j]);
    fmu.set("C_disk", kCDisk);
    fmu.set("G_disk_env", kGDiskEnv);
    fmu.set("C_env", kCEnv);
    fmu.set("G_room", kGRoom);
}

int main(int argc, char **argv) {
    try {
        require_ok(argc == 2, "Usage: arm_pinn_fmu_test <unpacked-fmu-directory>");
        const fs::path root = fs::absolute(argv[1]);
        require_ok(fs::exists(root / "modelDescription.xml"),
                   "The argument must be an unpacked FMU directory");
        FmuApi fmu(root);

        set_physical_parameters(fmu);
        fmu.set("ambient_temperature", kAmbient);
        for (std::size_t ch = 0; ch < kInitialTemperature.size(); ++ch) {
            const std::string index = "[" + std::to_string(ch + 1) + "]";
            fmu.set("initial_temperature" + index, kInitialTemperature[ch]);
            fmu.set("mv" + index, 0.0);
        }
        fmu.initialize();

        const double initial = fmu.get("temperature[1]");
        std::printf("t=0.0 s | PV=[");
        for (std::size_t ch = 0; ch < kInitialTemperature.size(); ++ch) {
            const double pv = fmu.get("temperature[" + std::to_string(ch + 1) + "]");
            require_ok(std::isfinite(pv), "Initial PV is not finite");
            std::printf("%s%.6f", ch == 0 ? "" : ", ", pv);
        }
        std::printf("]\n");

        for (int step = 0; step < kSteps; ++step) {
            // Example input: heat channel 1 at 100%, leave channels 2..4 off.
            // Replace kMvPercent with your controller's output each cycle.
            for (std::size_t ch = 0; ch < kMvPercent.size(); ++ch)
                fmu.set("mv[" + std::to_string(ch + 1) + "]", kMvPercent[ch]);

            fmu.step(step * kStepSeconds, kStepSeconds);
            std::printf("t=%.1f s | MV=[", (step + 1) * kStepSeconds);
            for (std::size_t ch = 0; ch < kMvPercent.size(); ++ch)
                std::printf("%s%.1f", ch == 0 ? "" : ", ", kMvPercent[ch]);
            std::printf("] | PV=[");
            for (std::size_t ch = 0; ch < kMvPercent.size(); ++ch) {
                const double pv = fmu.get("temperature[" + std::to_string(ch + 1) + "]");
                require_ok(std::isfinite(pv), "FMU returned a non-finite PV");
                std::printf("%s%.6f", ch == 0 ? "" : ", ", pv);
            }
            const double disk = fmu.get("disk_temperature");
            const double environment = fmu.get("environment_temperature");
            require_ok(std::isfinite(disk) && std::isfinite(environment),
                       "FMU returned a non-finite latent state");
            std::printf("] | disk=%.6f environment=%.6f\n", disk, environment);
        }
        const double final_temperature = fmu.get("temperature[1]");
        require_ok(final_temperature > initial, "Heating input did not increase temperature[1]");
        fmu.finish();
        std::printf("PASS: ARM FMI 2 PINN FMU executed; initial=%.8f final=%.8f\n",
                    initial, final_temperature);
        return EXIT_SUCCESS;
    } catch (const std::exception &error) {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return EXIT_FAILURE;
    }
}
