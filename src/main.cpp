#include "Engine.h"
#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <limits>

using namespace EngineSimulator;

void printMainMenu() {
    std::cout << "\n╔══════════════════════════════════════════════════════════════╗\n";
    std::cout << "║        ADVANCED ENGINE SIMULATOR - MAIN MENU                 ║\n";
    std::cout << "╠══════════════════════════════════════════════════════════════╣\n";
    std::cout << "║  1. Load Engine Preset                                       ║\n";
    std::cout << "║  2. Create Custom Engine                                     ║\n";
    std::cout << "║  3. View Engine Specifications                               ║\n";
    std::cout << "║  4. Run Dyno Test (Full RPM Sweep)                           ║\n";
    std::cout << "║  5. Test at Specific RPM                                     ║\n";
    std::cout << "║  6. Modify Engine Parameters                                 ║\n";
    std::cout << "║  7. Export Dyno Data (CSV)                                   ║\n";
    std::cout << "║  8. Export Dyno Data (Gnuplot)                               ║\n";
    std::cout << "║  9. Compare Tuning Settings                                  ║\n";
    std::cout << "║  0. Exit                                                     ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════════╝\n";
    std::cout << "Enter choice: ";
}

void printPresetMenu() {
    std::cout << "\n╔══════════════════════════════════════════════════════════════╗\n";
    std::cout << "║                    ENGINE PRESETS                            ║\n";
    std::cout << "╠══════════════════════════════════════════════════════════════╣\n";
    std::cout << "║  1. Honda K20A (Civic Type R)         - 2.0L NA I4          ║\n";
    std::cout << "║  2. Toyota 2JZ-GTE (Supra Turbo)      - 3.0L TT I6          ║\n";
    std::cout << "║  3. Chevrolet LS7 (Corvette Z06)      - 7.0L NA V8          ║\n";
    std::cout << "║  4. Ford 2.3L EcoBoost                - 2.3L Turbo I4       ║\n";
    std::cout << "║  5. Dodge 6.2L HEMI Hellcat           - 6.2L S/C V8         ║\n";
    std::cout << "║  0. Back                                                     ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════════╝\n";
    std::cout << "Enter choice: ";
}

EngineConfig createCustomEngine() {
    EngineConfig cfg;

    std::cout << "\n=== Custom Engine Configuration ===\n";

    std::cout << "Engine name: ";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::getline(std::cin, cfg.name);

    std::cout << "Number of cylinders: ";
    std::cin >> cfg.cylinders;

    std::cout << "Displacement (liters): ";
    std::cin >> cfg.displacement;

    std::cout << "Bore (mm): ";
    std::cin >> cfg.bore;

    std::cout << "Stroke (mm): ";
    std::cin >> cfg.stroke;

    std::cout << "Compression ratio: ";
    std::cin >> cfg.compressionRatio;

    std::cout << "Max RPM: ";
    std::cin >> cfg.maxRPM;

    std::cout << "Redline RPM: ";
    std::cin >> cfg.redlineRPM;

    std::cout << "Valves per cylinder: ";
    std::cin >> cfg.valvesPerCylinder;

    std::cout << "\nInduction Type:\n";
    std::cout << "  1. Naturally Aspirated\n";
    std::cout << "  2. Turbocharged\n";
    std::cout << "  3. Supercharged\n";
    std::cout << "  4. Twin-Turbo\n";
    std::cout << "Choice: ";
    int inductionChoice;
    std::cin >> inductionChoice;

    switch (inductionChoice) {
        case 1: cfg.inductionType = InductionType::NATURALLY_ASPIRATED; break;
        case 2: cfg.inductionType = InductionType::TURBOCHARGED; break;
        case 3: cfg.inductionType = InductionType::SUPERCHARGED; break;
        case 4: cfg.inductionType = InductionType::TWIN_TURBO; break;
        default: cfg.inductionType = InductionType::NATURALLY_ASPIRATED;
    }

    if (cfg.inductionType != InductionType::NATURALLY_ASPIRATED) {
        std::cout << "Target boost pressure (bar): ";
        std::cin >> cfg.boostPressure;
    }

    std::cout << "Variable Valve Timing? (1=Yes, 0=No): ";
    int vvt;
    std::cin >> vvt;
    cfg.variableValveTiming = (vvt == 1);

    return cfg;
}

void modifyEngineParameters(Engine& engine) {
    std::cout << "\n=== Modify Engine Parameters ===\n";
    std::cout << "1. Compression Ratio\n";
    std::cout << "2. Boost Pressure\n";
    std::cout << "3. Variable Valve Timing\n";
    std::cout << "4. Turbo Efficiency\n";
    std::cout << "5. Intercooler Efficiency\n";
    std::cout << "6. Air-Fuel Ratio (Lambda)\n";
    std::cout << "0. Back\n";
    std::cout << "Enter choice: ";

    int choice;
    std::cin >> choice;

    EngineConfig& cfg = engine.getConfigMutable();

    switch (choice) {
        case 1: {
            std::cout << "Current compression ratio: " << cfg.compressionRatio << "\n";
            std::cout << "New compression ratio: ";
            std::cin >> cfg.compressionRatio;
            break;
        }
        case 2: {
            if (cfg.inductionType != InductionType::NATURALLY_ASPIRATED) {
                std::cout << "Current boost: " << cfg.boostPressure << " bar\n";
                std::cout << "New boost pressure (bar): ";
                std::cin >> cfg.boostPressure;
            } else {
                std::cout << "Engine is naturally aspirated!\n";
            }
            break;
        }
        case 3: {
            std::cout << "Enable VVT? (1=Yes, 0=No): ";
            int vvt;
            std::cin >> vvt;
            cfg.variableValveTiming = (vvt == 1);
            break;
        }
        case 4: {
            std::cout << "Current turbo efficiency: " << cfg.turboEfficiency << "\n";
            std::cout << "New turbo efficiency (0-1): ";
            std::cin >> cfg.turboEfficiency;
            break;
        }
        case 5: {
            std::cout << "Current intercooler efficiency: " << cfg.intercoolerEfficiency << "\n";
            std::cout << "New intercooler efficiency (0-1): ";
            std::cin >> cfg.intercoolerEfficiency;
            break;
        }
        case 6: {
            double lambda;
            std::cout << "Current lambda: " << engine.getState().lambda << "\n";
            std::cout << "New lambda (0.7-1.5, 1.0=stoichiometric): ";
            std::cin >> lambda;
            engine.setLambda(lambda);
            break;
        }
    }
}

void compareTuningSettings(Engine& engine) {
    std::cout << "\n=== Tuning Comparison ===\n";
    std::cout << "Testing different air-fuel ratios...\n\n";

    double testRPM;
    std::cout << "Test RPM: ";
    std::cin >> testRPM;

    std::cout << "\n╔═══════════╦═══════════╦═══════════╦═══════════╦══════════╗\n";
    std::cout << "║  Lambda   ║   AFR     ║  Power    ║  Torque   ║   BSFC   ║\n";
    std::cout << "║           ║           ║   (kW)    ║   (Nm)    ║ (g/kWh)  ║\n";
    std::cout << "╠═══════════╬═══════════╬═══════════╬═══════════╬══════════╣\n";

    for (double lambda = 0.80; lambda <= 1.30; lambda += 0.05) {
        engine.setLambda(lambda);
        engine.setRPM(testRPM);
        engine.setThrottle(1.0);

        for (int i = 0; i < 10; i++) {
            engine.update(0.01);
        }

        double afr = lambda * STOICHIOMETRIC_RATIO;
        std::cout << "║ " << std::setw(9) << std::fixed << std::setprecision(2) << lambda << " ║ "
                  << std::setw(9) << std::setprecision(2) << afr << " ║ "
                  << std::setw(9) << std::setprecision(2) << engine.getPower() << " ║ "
                  << std::setw(9) << std::setprecision(1) << engine.getTorque() << " ║ "
                  << std::setw(8) << std::setprecision(1) << engine.getBSFC() << " ║\n";
    }

    std::cout << "╚═══════════╩═══════════╩═══════════╩═══════════╩══════════╝\n";
}

int main() {
    std::cout << "╔══════════════════════════════════════════════════════════════╗\n";
    std::cout << "║                                                              ║\n";
    std::cout << "║        ADVANCED REALISTIC ENGINE SIMULATOR v1.0              ║\n";
    std::cout << "║                                                              ║\n";
    std::cout << "║  Features:                                                   ║\n";
    std::cout << "║  • Realistic thermodynamic calculations                      ║\n";
    std::cout << "║  • Forced induction modeling (turbo/supercharger)            ║\n";
    std::cout << "║  • Friction and pumping losses                               ║\n";
    std::cout << "║  • Volumetric efficiency modeling                            ║\n";
    std::cout << "║  • Air-fuel ratio effects                                    ║\n";
    std::cout << "║  • Heat transfer and thermal efficiency                      ║\n";
    std::cout << "║  • Multiple engine presets                                   ║\n";
    std::cout << "║                                                              ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════════╝\n";

    // Start with a default engine
    Engine engine(Engine::createPresetConfig("honda_k20"));
    bool engineLoaded = true;

    int choice;
    do {
        printMainMenu();
        std::cin >> choice;

        switch (choice) {
            case 1: { // Load preset
                printPresetMenu();
                int presetChoice;
                std::cin >> presetChoice;

                std::string presetName;
                switch (presetChoice) {
                    case 1: presetName = "honda_k20"; break;
                    case 2: presetName = "2jz_gte"; break;
                    case 3: presetName = "ls7"; break;
                    case 4: presetName = "ecoboost"; break;
                    case 5: presetName = "hellcat"; break;
                    default: continue;
                }

                engine = Engine(Engine::createPresetConfig(presetName));
                engineLoaded = true;
                std::cout << "\n✓ Engine loaded successfully!\n";
                break;
            }

            case 2: { // Create custom engine
                EngineConfig cfg = createCustomEngine();
                engine = Engine(cfg);
                engineLoaded = true;
                std::cout << "\n✓ Custom engine created successfully!\n";
                break;
            }

            case 3: { // View specs
                if (!engineLoaded) {
                    std::cout << "\nNo engine loaded!\n";
                    break;
                }
                engine.printEngineSpecs();
                break;
            }

            case 4: { // Run dyno test
                if (!engineLoaded) {
                    std::cout << "\nNo engine loaded!\n";
                    break;
                }

                double startRPM, endRPM, step;
                std::cout << "\nStart RPM: ";
                std::cin >> startRPM;
                std::cout << "End RPM: ";
                std::cin >> endRPM;
                std::cout << "RPM step: ";
                std::cin >> step;

                std::cout << "\nRunning dyno sweep...\n";
                engine.runDynoSweep(startRPM, endRPM, step);
                engine.printDynoResults();
                break;
            }

            case 5: { // Test at specific RPM
                if (!engineLoaded) {
                    std::cout << "\nNo engine loaded!\n";
                    break;
                }

                double rpm, throttle;
                std::cout << "\nRPM: ";
                std::cin >> rpm;
                std::cout << "Throttle (0-1): ";
                std::cin >> throttle;

                engine.setRPM(rpm);
                engine.setThrottle(throttle);

                // Update multiple times for turbo spool
                for (int i = 0; i < 20; i++) {
                    engine.update(0.01);
                }

                engine.printCurrentState();
                break;
            }

            case 6: { // Modify parameters
                if (!engineLoaded) {
                    std::cout << "\nNo engine loaded!\n";
                    break;
                }
                modifyEngineParameters(engine);
                break;
            }

            case 7: { // Export CSV
                if (!engineLoaded || engine.getDynoResults().empty()) {
                    std::cout << "\nNo dyno data available! Run a dyno test first.\n";
                    break;
                }

                std::string filename;
                std::cout << "Filename (e.g., dyno_data.csv): ";
                std::cin >> filename;
                engine.exportDynoToCSV(filename);
                break;
            }

            case 8: { // Export Gnuplot
                if (!engineLoaded || engine.getDynoResults().empty()) {
                    std::cout << "\nNo dyno data available! Run a dyno test first.\n";
                    break;
                }

                std::string filename;
                std::cout << "Filename (e.g., dyno_data.dat): ";
                std::cin >> filename;
                engine.exportDynoToGnuplot(filename);
                break;
            }

            case 9: { // Compare tuning
                if (!engineLoaded) {
                    std::cout << "\nNo engine loaded!\n";
                    break;
                }
                compareTuningSettings(engine);
                break;
            }

            case 0:
                std::cout << "\nThank you for using Advanced Engine Simulator!\n";
                break;

            default:
                std::cout << "\nInvalid choice!\n";
        }

    } while (choice != 0);

    return 0;
}
