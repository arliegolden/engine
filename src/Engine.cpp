#include "Engine.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cmath>
#include <algorithm>

namespace EngineSimulator {

Engine::Engine(const EngineConfig& cfg) : config(cfg) {
    reset();
}

void Engine::reset() {
    state = EngineState();
    state.rpm = config.idleRPM;
    state.oilTemp = config.oilTemperature;
    state.coolantTemp = config.coolantTemperature;
    state.lambda = 1.0;
    state.turboRPM = 0.0;
    dynoResults.clear();
}

void Engine::setRPM(double rpm) {
    state.rpm = std::min(std::max(rpm, 0.0), config.maxRPM);
}

void Engine::setThrottle(double position) {
    state.throttlePosition = std::min(std::max(position, 0.0), 1.0);
}

void Engine::setLambda(double lambda) {
    state.lambda = std::min(std::max(lambda, 0.7), 1.5);
}

double Engine::calculatePeakTorqueRPM() const {
    // Peak torque typically occurs at 60-70% of max RPM for NA engines
    // Lower for turbocharged engines (around 40-50%)
    double peakRPMRatio = (config.inductionType == InductionType::NATURALLY_ASPIRATED) ?
                          0.65 : 0.45;
    return config.maxRPM * peakRPMRatio;
}

void Engine::updateThermodynamics(double dt) {
    // Calculate volumetric efficiency
    double peakTorqueRPM = calculatePeakTorqueRPM();
    state.volumetricEfficiency = EnginePhysics::calculateVolumetricEfficiency(
        state.rpm,
        peakTorqueRPM,
        config.volumetricEfficiency,
        config.variableValveTiming
    );

    // Calculate manifold pressure based on throttle and boost
    if (config.inductionType == InductionType::NATURALLY_ASPIRATED) {
        // NA: manifold pressure varies with throttle
        state.manifoldPressure = ATMOSPHERIC_PRESSURE *
                                 (0.3 + 0.7 * state.throttlePosition);
        state.boostPressure = 0.0;
    } else {
        // Forced induction handled in updateForcedInduction
    }

    // Calculate manifold temperature
    if (state.manifoldPressure > ATMOSPHERIC_PRESSURE) {
        // Boosted: calculate compressor outlet temp
        double pressureRatio = state.manifoldPressure / ATMOSPHERIC_PRESSURE;
        double compressorOutlet = ForcedInduction::calculateCompressorOutletTemp(
            AMBIENT_TEMPERATURE,
            pressureRatio,
            config.turboEfficiency
        );

        // Apply intercooler if present
        if (config.inductionType != InductionType::NATURALLY_ASPIRATED) {
            state.manifoldTemp = ForcedInduction::calculateIntercoolerTemp(
                compressorOutlet,
                AMBIENT_TEMPERATURE,
                config.intercoolerEfficiency
            );
        } else {
            state.manifoldTemp = compressorOutlet;
        }
    } else {
        state.manifoldTemp = AMBIENT_TEMPERATURE + 10.0; // Slight heating
    }

    // Calculate air mass flow
    state.airMassFlow = EnginePhysics::calculateAirMassFlow(
        config.displacement,
        state.rpm,
        state.volumetricEfficiency,
        state.manifoldPressure,
        state.manifoldTemp
    );

    // Calculate fuel mass flow based on lambda
    state.fuelMassFlow = state.airMassFlow / (STOICHIOMETRIC_RATIO * state.lambda);

    // Update load based on throttle and actual air flow
    double maxAirFlow = EnginePhysics::calculateAirMassFlow(
        config.displacement,
        state.rpm,
        config.volumetricEfficiency,
        ATMOSPHERIC_PRESSURE * 2.0,
        AMBIENT_TEMPERATURE
    );
    state.load = (maxAirFlow > 0.001) ? (state.airMassFlow / maxAirFlow) : 0.0;
    state.load = std::min(state.load, 1.0);
}

void Engine::updateForcedInduction(double dt) {
    if (config.inductionType == InductionType::NATURALLY_ASPIRATED) {
        state.boostPressure = 0.0;
        state.turboRPM = 0.0;
        return;
    }

    double newTurboRPM = state.turboRPM;

    if (config.inductionType == InductionType::TURBOCHARGED ||
        config.inductionType == InductionType::TWIN_TURBO) {

        // Estimate exhaust temp and mass flow (need better initial guess)
        double estimatedLoad = state.throttlePosition;
        double estimatedExhaustTemp = EnginePhysics::calculateExhaustGasTemp(
            AMBIENT_TEMPERATURE + 50.0,
            config.compressionRatio,
            state.lambda,
            estimatedLoad
        );

        // Estimate exhaust mass flow based on displacement and RPM
        double estimatedAirFlow = EnginePhysics::calculateAirMassFlow(
            config.displacement,
            state.rpm,
            config.volumetricEfficiency * 0.85,
            ATMOSPHERIC_PRESSURE,
            AMBIENT_TEMPERATURE + 30.0
        );
        double estimatedExhaustFlow = estimatedAirFlow * (1.0 + 1.0 / (STOICHIOMETRIC_RATIO * state.lambda));

        // Wastegate control - use target boost for comparison
        double wastegatePos = ForcedInduction::calculateWastegatePosition(
            state.boostPressure,
            config.boostPressure,
            config.wastegateSpring,
            true // Electronic boost control
        );

        // Calculate turbo boost
        double turboManifoldPressure = ForcedInduction::calculateTurboBoost(
            estimatedExhaustFlow * state.throttlePosition,
            estimatedExhaustTemp,
            state.rpm,
            state.turboRPM,
            config.turboInertia,
            config.turboEfficiency,
            wastegatePos,
            dt,
            newTurboRPM
        );

        state.turboRPM = newTurboRPM;

        // Throttle controls airflow by limiting manifold pressure
        // At closed throttle: manifold vacuum (~0.3 bar absolute)
        // At open throttle: full boost available
        if (state.throttlePosition < 0.1) {
            // Closed throttle = vacuum
            state.manifoldPressure = ATMOSPHERIC_PRESSURE * 0.3;
        } else {
            // Interpolate between atmospheric and full boost based on throttle
            double minPressure = ATMOSPHERIC_PRESSURE * 0.5;  // Part throttle vacuum
            state.manifoldPressure = minPressure + (turboManifoldPressure - minPressure) * state.throttlePosition;
        }

        // Boost pressure in bar (gauge)
        state.boostPressure = (state.manifoldPressure - ATMOSPHERIC_PRESSURE) / BAR_TO_PA;
        state.boostPressure = std::max(0.0, state.boostPressure);

        // Update exhaust temp with actual conditions
        state.exhaustTemp = estimatedExhaustTemp;

    } else if (config.inductionType == InductionType::SUPERCHARGED) {
        // Supercharger boost - directly use target boost with RPM scaling
        // Superchargers make instant boost that scales with RPM
        double rpmFactor = std::min(state.rpm / (config.maxRPM * 0.5), 1.0);  // Full boost at half max RPM

        // Target boost in absolute pressure
        double targetBoostAbsolute = ATMOSPHERIC_PRESSURE + (config.boostPressure * BAR_TO_PA);

        // Supercharger makes boost proportional to RPM
        double superchargerPressure = ATMOSPHERIC_PRESSURE +
                                      (targetBoostAbsolute - ATMOSPHERIC_PRESSURE) * rpmFactor;

        // Throttle controls manifold pressure
        if (state.throttlePosition < 0.1) {
            state.manifoldPressure = ATMOSPHERIC_PRESSURE * 0.3;
        } else {
            double minPressure = ATMOSPHERIC_PRESSURE * 0.5;
            state.manifoldPressure = minPressure + (superchargerPressure - minPressure) * state.throttlePosition;
        }

        state.boostPressure = (state.manifoldPressure - ATMOSPHERIC_PRESSURE) / BAR_TO_PA;
        state.boostPressure = std::max(0.0, state.boostPressure);
    }
}

void Engine::updateCombustion() {
    // Mass per cycle
    double cyclesPerSecond = state.rpm / 120.0; // 4-stroke: 2 revs per cycle
    double airMassPerCycle = (cyclesPerSecond > 0.001) ?
                             (state.airMassFlow / cyclesPerSecond) : 0.0;
    double fuelMassPerCycle = (cyclesPerSecond > 0.001) ?
                              (state.fuelMassFlow / cyclesPerSecond) : 0.0;

    // Calculate IMEP
    double displacementM3 = config.displacement * LITER_TO_M3;
    state.imep = EnginePhysics::calculateIMEP(
        airMassPerCycle,
        fuelMassPerCycle,
        displacementM3,
        config.compressionRatio,
        COMBUSTION_EFFICIENCY
    );

    // Calculate thermal efficiency
    state.thermalEfficiency = EnginePhysics::calculateThermalEfficiency(
        config.compressionRatio,
        config.fuelType,
        state.lambda
    );
}

void Engine::updateFrictionLosses() {
    // Calculate FMEP
    state.fmep = EnginePhysics::calculateFMEP(
        state.rpm,
        config.bore,
        config.stroke,
        config.cylinders
    );

    // Calculate PMEP
    double pmep = EnginePhysics::calculatePMEP(
        state.throttlePosition,
        state.rpm,
        state.manifoldPressure
    );

    // Calculate BMEP
    state.bmep = state.imep - state.fmep - pmep;
    state.bmep = std::max(state.bmep, 0.0);

    // Calculate torque and power
    double displacementM3 = config.displacement * LITER_TO_M3;
    state.torque = EnginePhysics::calculateTorque(state.bmep, displacementM3);
    state.power = EnginePhysics::calculatePower(state.torque, state.rpm);

    // Subtract supercharger parasitic loss if applicable
    if (config.inductionType == InductionType::SUPERCHARGED) {
        double parasiticLoss = ForcedInduction::calculateSuperchargerParasiticLoss(
            state.rpm,
            state.manifoldPressure,
            3.0, // drive ratio
            config.turboEfficiency
        );
        state.power = std::max(0.0, state.power - parasiticLoss);
        state.torque = (state.rpm > 100.0) ?
                       (state.power * 1000.0) / (state.rpm * RPM_TO_RAD_S) : 0.0;
    }

    // Calculate BSFC
    state.bsfc = EnginePhysics::calculateBSFC(state.power, state.fuelMassFlow);
}

void Engine::updateHeatTransfer() {
    // Calculate heat rejection
    double fuelPower = state.fuelMassFlow * EnginePhysics::getFuelEnergyDensity(config.fuelType) / 1000.0;
    double heatRejection = EnginePhysics::calculateHeatRejection(
        fuelPower,
        state.power,
        config.coolingEfficiency
    );

    // Update exhaust temperature if not already calculated by turbo
    if (config.inductionType == InductionType::NATURALLY_ASPIRATED ||
        config.inductionType == InductionType::SUPERCHARGED) {
        state.exhaustTemp = EnginePhysics::calculateExhaustGasTemp(
            state.manifoldTemp,
            config.compressionRatio,
            state.lambda,
            state.load
        );
    }
}

void Engine::update(double dt) {
    updateThermodynamics(dt);
    updateForcedInduction(dt);
    updateCombustion();
    updateFrictionLosses();
    updateHeatTransfer();
}

void Engine::runDynoSweep(double startRPM, double endRPM, double rpmStep, double throttle) {
    runDynoSweep(startRPM, endRPM, rpmStep, throttle, 1.0);
}

void Engine::runDynoSweep(double startRPM, double endRPM, double rpmStep, double throttle, double lambda) {
    dynoResults.clear();

    setThrottle(throttle);
    setLambda(lambda);

    // Simulate turbo spool-up more realistically
    double dt = 0.01; // 10ms time step

    for (double rpm = startRPM; rpm <= endRPM; rpm += rpmStep) {
        setRPM(rpm);

        // Run multiple updates to allow turbo to spool
        for (int i = 0; i < 20; i++) {
            update(dt);
        }

        DynoData data;
        data.rpm = rpm;
        data.torque = state.torque;
        data.power = state.power;
        data.powerHP = state.power * KW_TO_HP;
        data.bsfc = state.bsfc;
        data.afr = state.lambda * STOICHIOMETRIC_RATIO;
        data.boost = state.boostPressure;
        data.egt = state.exhaustTemp;

        dynoResults.push_back(data);
    }
}

double Engine::getPeakPower(double& outRPM) const {
    double maxPower = 0.0;
    outRPM = 0.0;

    for (const auto& data : dynoResults) {
        if (data.power > maxPower) {
            maxPower = data.power;
            outRPM = data.rpm;
        }
    }

    return maxPower;
}

double Engine::getPeakTorque(double& outRPM) const {
    double maxTorque = 0.0;
    outRPM = 0.0;

    for (const auto& data : dynoResults) {
        if (data.torque > maxTorque) {
            maxTorque = data.torque;
            outRPM = data.rpm;
        }
    }

    return maxTorque;
}

double Engine::getPowerAtRPM(double rpm, double throttle) {
    setRPM(rpm);
    setThrottle(throttle);
    update(0.01);
    return state.power;
}

double Engine::getTorqueAtRPM(double rpm, double throttle) {
    setRPM(rpm);
    setThrottle(throttle);
    update(0.01);
    return state.torque;
}

void Engine::exportDynoToCSV(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return;
    }

    file << "RPM,Torque(Nm),Power(kW),Power(HP),BSFC(g/kWh),AFR,Boost(bar),EGT(K)\n";

    for (const auto& data : dynoResults) {
        file << std::fixed << std::setprecision(2)
             << data.rpm << ","
             << data.torque << ","
             << data.power << ","
             << data.powerHP << ","
             << data.bsfc << ","
             << data.afr << ","
             << data.boost << ","
             << data.egt << "\n";
    }

    file.close();
    std::cout << "Dyno data exported to " << filename << std::endl;
}

void Engine::exportDynoToGnuplot(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return;
    }

    file << "# RPM Torque(Nm) Power(kW) Power(HP) BSFC(g/kWh) Boost(bar)\n";

    for (const auto& data : dynoResults) {
        file << std::fixed << std::setprecision(2)
             << data.rpm << " "
             << data.torque << " "
             << data.power << " "
             << data.powerHP << " "
             << data.bsfc << " "
             << data.boost << "\n";
    }

    file.close();
    std::cout << "Gnuplot data exported to " << filename << std::endl;
}

void Engine::printDynoResults() const {
    std::cout << "\n╔══════════════════════════════════════════════════════════════════════════════╗\n";
    std::cout << "║                          DYNO RESULTS - " << config.name;
    std::cout << std::string(std::max(0, 43 - static_cast<int>(config.name.length())), ' ') << "║\n";
    std::cout << "╠════════╦═════════╦═══════════╦═══════════╦═══════════╦═════════╦═══════════╣\n";
    std::cout << "║  RPM   ║ Torque  ║  Power    ║  Power    ║   BSFC    ║  Boost  ║    EGT    ║\n";
    std::cout << "║        ║  (Nm)   ║   (kW)    ║   (HP)    ║  (g/kWh)  ║  (bar)  ║    (K)    ║\n";
    std::cout << "╠════════╬═════════╬═══════════╬═══════════╬═══════════╬═════════╬═══════════╣\n";

    for (const auto& data : dynoResults) {
        std::cout << "║ " << std::setw(6) << std::fixed << std::setprecision(0) << data.rpm << " ║ "
                  << std::setw(7) << std::setprecision(1) << data.torque << " ║ "
                  << std::setw(9) << std::setprecision(2) << data.power << " ║ "
                  << std::setw(9) << std::setprecision(2) << data.powerHP << " ║ "
                  << std::setw(9) << std::setprecision(1) << data.bsfc << " ║ "
                  << std::setw(7) << std::setprecision(2) << data.boost << " ║ "
                  << std::setw(9) << std::setprecision(0) << data.egt << " ║\n";
    }

    std::cout << "╚════════╩═════════╩═══════════╩═══════════╩═══════════╩═════════╩═══════════╝\n";

    // Print peak values
    double peakPowerRPM, peakTorqueRPM;
    double peakPower = getPeakPower(peakPowerRPM);
    double peakTorque = getPeakTorque(peakTorqueRPM);

    std::cout << "\nPeak Power: " << std::fixed << std::setprecision(2)
              << peakPower << " kW (" << (peakPower * KW_TO_HP) << " HP) @ "
              << peakPowerRPM << " RPM\n";
    std::cout << "Peak Torque: " << peakTorque << " Nm ("
              << (peakTorque * NM_TO_LBFT) << " lb-ft) @ "
              << peakTorqueRPM << " RPM\n\n";
}

void Engine::printCurrentState() const {
    std::cout << "\n╔═══════════════════════════════════════════════════════════╗\n";
    std::cout << "║                    ENGINE STATE                           ║\n";
    std::cout << "╠═══════════════════════════════════════════════════════════╣\n";
    std::cout << "║ RPM:              " << std::setw(10) << std::fixed << std::setprecision(0)
              << state.rpm << "                            ║\n";
    std::cout << "║ Throttle:         " << std::setw(10) << std::setprecision(1)
              << (state.throttlePosition * 100.0) << " %                       ║\n";
    std::cout << "║ Load:             " << std::setw(10) << std::setprecision(1)
              << (state.load * 100.0) << " %                       ║\n";
    std::cout << "║ Power:            " << std::setw(10) << std::setprecision(2)
              << state.power << " kW (" << (state.power * KW_TO_HP) << " HP)      ║\n";
    std::cout << "║ Torque:           " << std::setw(10) << std::setprecision(1)
              << state.torque << " Nm                      ║\n";
    std::cout << "║ BSFC:             " << std::setw(10) << std::setprecision(1)
              << state.bsfc << " g/kWh                  ║\n";
    std::cout << "║ AFR:              " << std::setw(10) << std::setprecision(2)
              << (state.lambda * STOICHIOMETRIC_RATIO) << ":1                        ║\n";

    if (config.inductionType != InductionType::NATURALLY_ASPIRATED) {
        std::cout << "║ Boost:            " << std::setw(10) << std::setprecision(2)
                  << state.boostPressure << " bar                     ║\n";
        if (config.inductionType == InductionType::TURBOCHARGED ||
            config.inductionType == InductionType::TWIN_TURBO) {
            std::cout << "║ Turbo RPM:        " << std::setw(10) << std::setprecision(0)
                      << state.turboRPM << "                            ║\n";
        }
    }

    std::cout << "║ Exhaust Temp:     " << std::setw(10) << std::setprecision(0)
              << state.exhaustTemp << " K (" << (state.exhaustTemp - 273.15) << " °C)   ║\n";
    std::cout << "║ Vol. Efficiency:  " << std::setw(10) << std::setprecision(1)
              << (state.volumetricEfficiency * 100.0) << " %                       ║\n";
    std::cout << "╚═══════════════════════════════════════════════════════════╝\n\n";
}

void Engine::printEngineSpecs() const {
    std::cout << "\n╔══════════════════════════════════════════════════════════════╗\n";
    std::cout << "║                    ENGINE SPECIFICATIONS                     ║\n";
    std::cout << "╠══════════════════════════════════════════════════════════════╣\n";
    std::cout << "║ Name:             " << std::setw(42) << std::left << config.name << "║\n" << std::right;
    std::cout << "║ Cylinders:        " << std::setw(10) << config.cylinders << "                                ║\n";
    std::cout << "║ Displacement:     " << std::setw(10) << std::fixed << std::setprecision(1)
              << config.displacement << " L                             ║\n";
    std::cout << "║ Bore x Stroke:    " << std::setw(10) << std::setprecision(1)
              << config.bore << " x " << config.stroke << " mm                    ║\n";
    std::cout << "║ Compression:      " << std::setw(10) << std::setprecision(1)
              << config.compressionRatio << ":1                             ║\n";
    std::cout << "║ Max RPM:          " << std::setw(10) << std::setprecision(0)
              << config.maxRPM << "                                ║\n";
    std::cout << "║ Redline:          " << std::setw(10) << config.redlineRPM << "                                ║\n";
    std::cout << "║ Valves/Cyl:       " << std::setw(10) << config.valvesPerCylinder << "                                ║\n";

    std::cout << "║ Induction:        ";
    switch (config.inductionType) {
        case InductionType::NATURALLY_ASPIRATED:
            std::cout << "Naturally Aspirated                     ║\n";
            break;
        case InductionType::TURBOCHARGED:
            std::cout << "Turbocharged                            ║\n";
            std::cout << "║ Target Boost:     " << std::setw(10) << std::setprecision(2)
                      << config.boostPressure << " bar                           ║\n";
            break;
        case InductionType::SUPERCHARGED:
            std::cout << "Supercharged                            ║\n";
            break;
        case InductionType::TWIN_TURBO:
            std::cout << "Twin-Turbo                              ║\n";
            break;
        case InductionType::TWIN_CHARGED:
            std::cout << "Twin-Charged (Turbo+Supercharger)      ║\n";
            break;
    }

    std::cout << "║ VVT:              " << (config.variableValveTiming ? "Yes" : "No ")
              << "                                       ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════════╝\n\n";
}

EngineConfig Engine::createPresetConfig(const std::string& presetName) {
    EngineConfig cfg;

    if (presetName == "honda_k20") {
        cfg.name = "Honda K20A (Civic Type R)";
        cfg.cylinders = 4;
        cfg.displacement = 2.0;
        cfg.bore = 86.0;
        cfg.stroke = 86.0;
        cfg.compressionRatio = 11.5;
        cfg.maxRPM = 8600.0;
        cfg.redlineRPM = 8000.0;
        cfg.valvesPerCylinder = 4;
        cfg.variableValveTiming = true;
        cfg.inductionType = InductionType::NATURALLY_ASPIRATED;
        cfg.volumetricEfficiency = 0.92;
    }
    else if (presetName == "2jz_gte") {
        cfg.name = "Toyota 2JZ-GTE (Supra Turbo)";
        cfg.cylinders = 6;
        cfg.displacement = 3.0;
        cfg.bore = 86.0;
        cfg.stroke = 86.0;
        cfg.compressionRatio = 8.5;
        cfg.maxRPM = 7000.0;
        cfg.redlineRPM = 6800.0;
        cfg.valvesPerCylinder = 4;
        cfg.inductionType = InductionType::TWIN_TURBO;
        cfg.boostPressure = 0.7;
        cfg.turboEfficiency = 0.68;
        cfg.intercoolerEfficiency = 0.80;
        cfg.volumetricEfficiency = 0.88;
    }
    else if (presetName == "ls7") {
        cfg.name = "Chevrolet LS7 (Corvette Z06)";
        cfg.cylinders = 8;
        cfg.displacement = 7.0;
        cfg.bore = 104.8;
        cfg.stroke = 101.6;
        cfg.compressionRatio = 11.0;
        cfg.maxRPM = 7100.0;
        cfg.redlineRPM = 7000.0;
        cfg.valvesPerCylinder = 2;
        cfg.layout = EngineLayout::V_ENGINE;
        cfg.inductionType = InductionType::NATURALLY_ASPIRATED;
        cfg.volumetricEfficiency = 0.70;  // Pushrod 2-valve design, less efficient than DOHC
    }
    else if (presetName == "ecoboost") {
        cfg.name = "Ford 2.3L EcoBoost";
        cfg.cylinders = 4;
        cfg.displacement = 2.3;
        cfg.bore = 87.5;
        cfg.stroke = 94.0;
        cfg.compressionRatio = 9.5;
        cfg.maxRPM = 6500.0;
        cfg.redlineRPM = 6300.0;
        cfg.valvesPerCylinder = 4;
        cfg.variableValveTiming = true;
        cfg.inductionType = InductionType::TURBOCHARGED;
        cfg.boostPressure = 1.0;
        cfg.turboEfficiency = 0.70;
        cfg.intercoolerEfficiency = 0.85;
        cfg.directInjection = true;
    }
    else if (presetName == "hellcat") {
        cfg.name = "Dodge 6.2L Supercharged HEMI";
        cfg.cylinders = 8;
        cfg.displacement = 6.2;
        cfg.bore = 103.9;
        cfg.stroke = 90.9;
        cfg.compressionRatio = 9.5;
        cfg.maxRPM = 6500.0;
        cfg.redlineRPM = 6200.0;
        cfg.valvesPerCylinder = 2;
        cfg.layout = EngineLayout::V_ENGINE;
        cfg.inductionType = InductionType::SUPERCHARGED;
        cfg.boostPressure = 0.95;  // 13.8 psi for 707 HP
        cfg.turboEfficiency = 0.78;  // Eaton TVS supercharger is efficient
        cfg.volumetricEfficiency = 0.95;  // Superchargers force air in
    }
    else if (presetName == "coyote_na") {
        cfg.name = "Ford 5.0L Coyote Gen 2 (Mustang GT)";
        cfg.cylinders = 8;
        cfg.displacement = 5.0;
        cfg.bore = 92.2;
        cfg.stroke = 92.7;
        cfg.compressionRatio = 11.0;
        cfg.maxRPM = 7500.0;
        cfg.redlineRPM = 7000.0;
        cfg.valvesPerCylinder = 4;
        cfg.layout = EngineLayout::V_ENGINE;
        cfg.variableValveTiming = true;  // Ti-VCT
        cfg.inductionType = InductionType::NATURALLY_ASPIRATED;
        cfg.volumetricEfficiency = 0.76;  // Tuned for accurate power output
    }
    else if (presetName == "coyote_tt") {
        cfg.name = "Ford 5.0L Coyote Gen 2 Twin Turbo";
        cfg.cylinders = 8;
        cfg.displacement = 5.0;
        cfg.bore = 92.2;
        cfg.stroke = 92.7;
        cfg.compressionRatio = 9.0;  // Lowered for boost
        cfg.maxRPM = 7000.0;
        cfg.redlineRPM = 6500.0;
        cfg.valvesPerCylinder = 4;
        cfg.layout = EngineLayout::V_ENGINE;
        cfg.variableValveTiming = true;
        cfg.inductionType = InductionType::TWIN_TURBO;
        cfg.boostPressure = 0.69;  // 10 psi boost for 750 HP
        cfg.turboEfficiency = 0.72;
        cfg.intercoolerEfficiency = 0.85;
        cfg.volumetricEfficiency = 0.88;
    }
    else if (presetName == "coyote_whipple") {
        cfg.name = "Ford 5.0L Coyote Gen 2 Whipple S/C";
        cfg.cylinders = 8;
        cfg.displacement = 5.0;
        cfg.bore = 92.2;
        cfg.stroke = 92.7;
        cfg.compressionRatio = 10.0;  // Slightly lowered
        cfg.maxRPM = 7000.0;
        cfg.redlineRPM = 6500.0;
        cfg.valvesPerCylinder = 4;
        cfg.layout = EngineLayout::V_ENGINE;
        cfg.variableValveTiming = true;
        cfg.inductionType = InductionType::SUPERCHARGED;
        cfg.boostPressure = 1.10;  // 16 psi for 750-800 HP
        cfg.turboEfficiency = 0.78;  // Whipple 2.9L is very efficient
        cfg.intercoolerEfficiency = 0.85;
        cfg.volumetricEfficiency = 0.95;  // Superchargers force air in
    }

    return cfg;
}

} // namespace EngineSimulator
