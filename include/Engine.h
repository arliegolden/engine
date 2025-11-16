#ifndef ENGINE_H
#define ENGINE_H

#include "EngineConfig.h"
#include "EnginePhysics.h"
#include "ForcedInduction.h"
#include <vector>
#include <string>
#include <memory>

namespace EngineSimulator {

struct EngineState {
    double rpm;
    double throttlePosition;        // 0-1
    double load;                    // 0-1
    double manifoldPressure;        // Pa (absolute)
    double manifoldTemp;            // K
    double boostPressure;           // Bar (gauge)
    double turboRPM;                // For turbocharged engines
    double lambda;                  // Air-fuel ratio lambda (1.0 = stoichiometric)
    double oilTemp;                 // °C
    double coolantTemp;             // °C
    double exhaustTemp;             // K

    // Calculated values
    double airMassFlow;             // kg/s
    double fuelMassFlow;            // kg/s
    double torque;                  // N·m
    double power;                   // kW
    double bsfc;                    // g/kWh
    double thermalEfficiency;       // 0-1
    double volumetricEfficiency;    // 0-1
    double bmep;                    // Pa
    double imep;                    // Pa
    double fmep;                    // Pa

    EngineState() :
        rpm(1000.0),
        throttlePosition(0.0),
        load(0.0),
        manifoldPressure(ATMOSPHERIC_PRESSURE),
        manifoldTemp(AMBIENT_TEMPERATURE),
        boostPressure(0.0),
        turboRPM(0.0),
        lambda(1.0),
        oilTemp(90.0),
        coolantTemp(85.0),
        exhaustTemp(AMBIENT_TEMPERATURE),
        airMassFlow(0.0),
        fuelMassFlow(0.0),
        torque(0.0),
        power(0.0),
        bsfc(0.0),
        thermalEfficiency(0.0),
        volumetricEfficiency(0.0),
        bmep(0.0),
        imep(0.0),
        fmep(0.0)
    {}
};

struct DynoData {
    double rpm;
    double torque;      // N·m
    double power;       // kW
    double powerHP;     // HP
    double bsfc;        // g/kWh
    double afr;         // Air-fuel ratio
    double boost;       // Bar (gauge)
    double egt;         // Exhaust gas temp (K)
};

class Engine {
private:
    EngineConfig config;
    EngineState state;
    std::vector<DynoData> dynoResults;

    // Internal simulation methods
    void updateThermodynamics(double dt);
    void updateForcedInduction(double dt);
    void updateFrictionLosses();
    void updateCombustion();
    void updateHeatTransfer();
    double calculatePeakTorqueRPM() const;

public:
    Engine(const EngineConfig& cfg);

    // Simulation control
    void setRPM(double rpm);
    void setThrottle(double position);  // 0-1
    void setLambda(double lambda);      // Air-fuel ratio
    void update(double dt);             // Update simulation with time step
    void reset();

    // Getters
    const EngineConfig& getConfig() const { return config; }
    const EngineState& getState() const { return state; }
    EngineConfig& getConfigMutable() { return config; }

    double getTorque() const { return state.torque; }
    double getPower() const { return state.power; }
    double getPowerHP() const { return state.power * KW_TO_HP; }
    double getRPM() const { return state.rpm; }
    double getBSFC() const { return state.bsfc; }
    double getBoost() const { return state.boostPressure; }
    double getExhaustTemp() const { return state.exhaustTemp; }

    // Performance testing
    void runDynoSweep(double startRPM, double endRPM, double rpmStep, double throttle = 1.0);
    void runDynoSweep(double startRPM, double endRPM, double rpmStep, double throttle, double lambda);
    const std::vector<DynoData>& getDynoResults() const { return dynoResults; }
    void clearDynoResults() { dynoResults.clear(); }

    // Data export
    void exportDynoToCSV(const std::string& filename) const;
    void exportDynoToGnuplot(const std::string& filename) const;
    void printDynoResults() const;
    void printCurrentState() const;
    void printEngineSpecs() const;

    // Analysis
    double getPeakPower(double& outRPM) const;
    double getPeakTorque(double& outRPM) const;
    double getPowerAtRPM(double rpm, double throttle = 1.0);
    double getTorqueAtRPM(double rpm, double throttle = 1.0);

    // Presets and configurations
    static EngineConfig createPresetConfig(const std::string& presetName);
};

} // namespace EngineSimulator

#endif // ENGINE_H
