#ifndef ENGINE_CONFIG_H
#define ENGINE_CONFIG_H

#include <string>

namespace EngineSimulator {

enum class InductionType {
    NATURALLY_ASPIRATED,
    TURBOCHARGED,
    SUPERCHARGED,
    TWIN_TURBO,
    TWIN_CHARGED  // Turbo + Supercharger
};

enum class FuelType {
    GASOLINE_87,
    GASOLINE_91,
    GASOLINE_93,
    GASOLINE_95,
    GASOLINE_98,
    E85,
    DIESEL,
    METHANOL
};

enum class EngineLayout {
    INLINE,
    V_ENGINE,
    FLAT,
    W_ENGINE,
    ROTARY
};

struct EngineConfig {
    // Basic engine parameters
    std::string name;
    int cylinders;
    double displacement;              // Liters
    double bore;                      // mm
    double stroke;                    // mm
    double compressionRatio;
    EngineLayout layout;

    // Performance parameters
    double maxRPM;
    double idleRPM;
    double redlineRPM;

    // Valvetrain
    int valvesPerCylinder;
    bool variableValveTiming;
    bool variableValveLift;

    // Induction system
    InductionType inductionType;
    FuelType fuelType;

    // Forced induction parameters
    double boostPressure;            // Bar (gauge pressure)
    double turboInertia;             // kg·m²
    double turboEfficiency;          // 0-1
    double intercoolerEfficiency;    // 0-1
    double wastegateSpring;          // Bar

    // Engine characteristics
    double volumetricEfficiency;     // Base VE at peak torque
    double fuelInjectionPressure;    // Bar
    bool directInjection;

    // Thermal properties
    double coolingEfficiency;        // 0-1
    double oilTemperature;           // °C
    double coolantTemperature;       // °C

    // Friction and losses
    double frictionCoefficient;
    double pumpingLossFactor;

    // Default constructor with typical NA engine values
    EngineConfig() :
        name("Generic Engine"),
        cylinders(4),
        displacement(2.0),
        bore(86.0),
        stroke(86.0),
        compressionRatio(10.5),
        layout(EngineLayout::INLINE),
        maxRPM(7000.0),
        idleRPM(800.0),
        redlineRPM(6500.0),
        valvesPerCylinder(4),
        variableValveTiming(false),
        variableValveLift(false),
        inductionType(InductionType::NATURALLY_ASPIRATED),
        fuelType(FuelType::GASOLINE_91),
        boostPressure(0.0),
        turboInertia(0.0001),
        turboEfficiency(0.65),
        intercoolerEfficiency(0.75),
        wastegateSpring(0.7),
        volumetricEfficiency(0.85),
        fuelInjectionPressure(3.5),
        directInjection(false),
        coolingEfficiency(0.80),
        oilTemperature(90.0),
        coolantTemperature(85.0),
        frictionCoefficient(0.15),
        pumpingLossFactor(0.10)
    {}
};

} // namespace EngineSimulator

#endif // ENGINE_CONFIG_H
