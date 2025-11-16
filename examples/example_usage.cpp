/**
 * Example program demonstrating programmatic usage of the Engine Simulator
 *
 * Compile and link with:
 *   g++ -std=c++17 -I../include example_usage.cpp ../src/*.cpp -o example
 */

#include "../include/Engine.h"
#include <iostream>
#include <iomanip>

using namespace EngineSimulator;

void exampleBasicUsage() {
    std::cout << "\n=== Example 1: Basic Engine Testing ===\n";

    // Load a preset engine
    auto config = Engine::createPresetConfig("2jz_gte");
    Engine engine(config);

    // Display specifications
    engine.printEngineSpecs();

    // Test at specific RPM
    engine.setRPM(4000);
    engine.setThrottle(1.0);  // Full throttle

    for (int i = 0; i < 20; i++) {
        engine.update(0.01);  // 10ms timestep
    }

    std::cout << "At 4000 RPM, full throttle:\n";
    std::cout << "  Power: " << engine.getPower() << " kW ("
              << engine.getPowerHP() << " HP)\n";
    std::cout << "  Torque: " << engine.getTorque() << " Nm\n";
    std::cout << "  Boost: " << engine.getBoost() << " bar\n";
}

void exampleDynoTest() {
    std::cout << "\n=== Example 2: Dyno Testing ===\n";

    // Create a custom engine
    EngineConfig config;
    config.name = "Custom Turbo 2.0L";
    config.cylinders = 4;
    config.displacement = 2.0;
    config.bore = 86.0;
    config.stroke = 86.0;
    config.compressionRatio = 9.0;
    config.maxRPM = 7500.0;
    config.inductionType = InductionType::TURBOCHARGED;
    config.boostPressure = 1.2;  // 1.2 bar boost
    config.turboEfficiency = 0.70;
    config.intercoolerEfficiency = 0.80;
    config.variableValveTiming = true;

    Engine engine(config);

    // Run dyno sweep
    engine.runDynoSweep(1000, 7500, 500);

    // Get peak values
    double peakPowerRPM, peakTorqueRPM;
    double peakPower = engine.getPeakPower(peakPowerRPM);
    double peakTorque = engine.getPeakTorque(peakTorqueRPM);

    std::cout << "Peak Performance:\n";
    std::cout << "  Power: " << peakPower << " kW ("
              << (peakPower * KW_TO_HP) << " HP) @ " << peakPowerRPM << " RPM\n";
    std::cout << "  Torque: " << peakTorque << " Nm @ " << peakTorqueRPM << " RPM\n";

    // Export data
    engine.exportDynoToCSV("custom_turbo_dyno.csv");
}

void exampleBoostComparison() {
    std::cout << "\n=== Example 3: Boost Level Comparison ===\n";

    auto config = Engine::createPresetConfig("ecoboost");

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "\nBoost   Peak Power     Peak Torque    Peak RPM\n";
    std::cout << "(bar)     (kW/HP)        (Nm)          (RPM)\n";
    std::cout << "------  -------------  -------------  --------\n";

    for (double boost = 0.5; boost <= 1.5; boost += 0.2) {
        config.boostPressure = boost;
        Engine engine(config);

        engine.runDynoSweep(1500, 6500, 250);

        double peakPowerRPM, peakTorqueRPM;
        double peakPower = engine.getPeakPower(peakPowerRPM);
        double peakTorque = engine.getPeakTorque(peakTorqueRPM);

        std::cout << std::setw(5) << boost << "   "
                  << std::setw(6) << peakPower << "/"
                  << std::setw(5) << (peakPower * KW_TO_HP) << "   "
                  << std::setw(8) << peakTorque << "       "
                  << std::setw(6) << peakPowerRPM << "\n";
    }
}

void exampleAFRTuning() {
    std::cout << "\n=== Example 4: Air-Fuel Ratio Tuning ===\n";

    auto config = Engine::createPresetConfig("honda_k20");
    Engine engine(config);

    double testRPM = 6000;  // Peak power RPM

    std::cout << "\nLambda   AFR     Power(kW)  Torque(Nm)  BSFC(g/kWh)\n";
    std::cout << "-------  ------  ---------  ----------  -----------\n";

    for (double lambda = 0.85; lambda <= 1.20; lambda += 0.05) {
        engine.setLambda(lambda);
        engine.setRPM(testRPM);
        engine.setThrottle(1.0);

        for (int i = 0; i < 10; i++) {
            engine.update(0.01);
        }

        double afr = lambda * STOICHIOMETRIC_RATIO;

        std::cout << std::fixed << std::setprecision(2)
                  << std::setw(7) << lambda << "  "
                  << std::setw(6) << afr << "  "
                  << std::setw(9) << engine.getPower() << "  "
                  << std::setw(10) << engine.getTorque() << "  "
                  << std::setw(11) << engine.getBSFC() << "\n";
    }
}

void exampleNAvsForced() {
    std::cout << "\n=== Example 5: NA vs Forced Induction Comparison ===\n";

    // Naturally Aspirated 3.0L
    auto naConfig = Engine::createPresetConfig("honda_k20");
    naConfig.displacement = 3.0;  // Scale up to 3.0L
    naConfig.name = "3.0L NA";
    Engine naEngine(naConfig);

    // Turbocharged 2.0L
    auto turboConfig = Engine::createPresetConfig("ecoboost");
    turboConfig.displacement = 2.0;
    turboConfig.boostPressure = 1.0;
    turboConfig.name = "2.0L Turbo";
    Engine turboEngine(turboConfig);

    // Supercharged 2.5L
    auto superConfig = Engine::createPresetConfig("hellcat");
    superConfig.displacement = 2.5;
    superConfig.name = "2.5L Supercharged";
    Engine superEngine(superConfig);

    // Run dyno tests
    naEngine.runDynoSweep(1500, 7000, 250);
    turboEngine.runDynoSweep(1500, 6500, 250);
    superEngine.runDynoSweep(1500, 6500, 250);

    // Compare results
    double naPowerRPM, turboPowerRPM, superPowerRPM;
    double naTorqueRPM, turboTorqueRPM, superTorqueRPM;

    double naPower = naEngine.getPeakPower(naPowerRPM);
    double naTorque = naEngine.getPeakTorque(naTorqueRPM);

    double turboPower = turboEngine.getPeakPower(turboPowerRPM);
    double turboTorque = turboEngine.getPeakTorque(turboTorqueRPM);

    double superPower = superEngine.getPeakPower(superPowerRPM);
    double superTorque = superEngine.getPeakTorque(superTorqueRPM);

    std::cout << std::fixed << std::setprecision(1);
    std::cout << "\nEngine Type         Displacement  Peak Power      Peak Torque\n";
    std::cout << "------------------  ------------  --------------  -------------\n";
    std::cout << "3.0L NA             3.0L          "
              << std::setw(6) << naPower << " kW      "
              << std::setw(6) << naTorque << " Nm\n";
    std::cout << "2.0L Turbo          2.0L          "
              << std::setw(6) << turboPower << " kW      "
              << std::setw(6) << turboTorque << " Nm\n";
    std::cout << "2.5L Supercharged   2.5L          "
              << std::setw(6) << superPower << " kW      "
              << std::setw(6) << superTorque << " Nm\n";

    std::cout << "\nSpecific Output (kW/L):\n";
    std::cout << "  NA:            " << (naPower / 3.0) << " kW/L\n";
    std::cout << "  Turbo:         " << (turboPower / 2.0) << " kW/L\n";
    std::cout << "  Supercharged:  " << (superPower / 2.5) << " kW/L\n";
}

int main() {
    std::cout << "╔══════════════════════════════════════════════════════════╗\n";
    std::cout << "║      Engine Simulator - Programmatic Usage Examples     ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════╝\n";

    exampleBasicUsage();
    exampleDynoTest();
    exampleBoostComparison();
    exampleAFRTuning();
    exampleNAvsForced();

    std::cout << "\n✓ All examples completed successfully!\n";
    std::cout << "Check 'custom_turbo_dyno.csv' for exported data.\n\n";

    return 0;
}
