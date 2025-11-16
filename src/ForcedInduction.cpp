#include "ForcedInduction.h"
#include <cmath>
#include <algorithm>

namespace EngineSimulator {

double ForcedInduction::calculateTurboBoost(
    double exhaustMassFlow,
    double exhaustTemp,
    double rpm,
    double turboRPM,
    double turboInertia,
    double turboEfficiency,
    double wastegatePosition,
    double dt,
    double& outNewTurboRPM)
{
    // Calculate exhaust energy available to drive turbine
    double cp_exhaust = 1150.0; // J/(kg·K) - specific heat of exhaust gases
    double exhaustPower = exhaustMassFlow * cp_exhaust * (exhaustTemp - AMBIENT_TEMPERATURE);

    // Wastegate reduces energy to turbine
    double effectiveExhaustPower = exhaustPower * (1.0 - wastegatePosition);

    // Calculate turbine power and torque
    double turbinePower = effectiveExhaustPower * turboEfficiency;
    double turboOmega = (turboRPM * 2.0 * PI) / 60.0; // rad/s

    // Turbo acceleration based on power and inertia
    // P = T * ω, so T = P / ω
    double turboTorque = (turboOmega > 10.0) ? (turbinePower / turboOmega) : 0.0;

    // Angular acceleration: α = T / I
    double turboAlpha = turboTorque / turboInertia;

    // Add drag/friction that increases with speed
    double turboDrag = 0.001 * turboOmega * turboOmega;
    turboAlpha -= turboDrag;

    // Update turbo RPM
    double deltaOmega = turboAlpha * dt;
    turboOmega = std::max(0.0, turboOmega + deltaOmega);
    outNewTurboRPM = (turboOmega * 60.0) / (2.0 * PI);

    // Limit realistic turbo RPM (typically 80,000 - 300,000 RPM)
    outNewTurboRPM = std::min(outNewTurboRPM, 300000.0);

    // Calculate pressure ratio from turbo RPM
    // Simplified compressor map: PR increases with RPM
    double maxPressureRatio = 3.5; // Typical for street turbos
    double normalizedSpeed = std::min(outNewTurboRPM / 150000.0, 1.0);
    double pressureRatio = 1.0 + (maxPressureRatio - 1.0) * normalizedSpeed * normalizedSpeed;

    // Account for compressor efficiency
    pressureRatio = 1.0 + (pressureRatio - 1.0) * turboEfficiency;

    // Convert to absolute pressure
    double boostPressure = ATMOSPHERIC_PRESSURE * pressureRatio;

    return boostPressure;
}

double ForcedInduction::calculateSuperchargerBoost(
    double rpm,
    double driveRatio,
    double displacement,
    double efficiency)
{
    // Supercharger speed
    double superchargerRPM = rpm * driveRatio;

    // Volumetric flow (m³/s)
    double volumeFlow = (displacement * superchargerRPM) / 60.0;

    // Convert to mass flow using ambient conditions
    double R_specific = GAS_CONSTANT / AIR_MOLAR_MASS;
    double airDensity = ATMOSPHERIC_PRESSURE / (R_specific * AMBIENT_TEMPERATURE);
    double massFlow = volumeFlow * airDensity * efficiency;

    // Pressure ratio based on mass flow and supercharger characteristics
    // Simplified model: higher RPM = higher pressure ratio
    double pressureRatio = 1.0 + (superchargerRPM / 20000.0) * efficiency;
    pressureRatio = std::min(pressureRatio, 2.5); // Typical limit

    double boostPressure = ATMOSPHERIC_PRESSURE * pressureRatio;

    return boostPressure;
}

double ForcedInduction::calculateCompressorOutletTemp(
    double inletTemp,
    double pressureRatio,
    double efficiency)
{
    // Isentropic compression followed by efficiency correction
    double gamma = 1.4; // For air

    // Isentropic temperature ratio
    double isentropicTempRatio = std::pow(pressureRatio, (gamma - 1.0) / gamma);

    // Actual temperature ratio accounting for efficiency
    double actualTempRatio = 1.0 + (isentropicTempRatio - 1.0) / efficiency;

    double outletTemp = inletTemp * actualTempRatio;

    return outletTemp;
}

double ForcedInduction::calculateIntercoolerTemp(
    double inletTemp,
    double ambientTemp,
    double effectiveness)
{
    // Intercooler reduces temperature towards ambient
    double tempDrop = (inletTemp - ambientTemp) * effectiveness;
    double outletTemp = inletTemp - tempDrop;

    // Add small pressure drop heating (typically 5-10K)
    outletTemp += 7.0;

    return outletTemp;
}

double ForcedInduction::calculateTurboSpoolRate(
    double currentRPM,
    double targetRPM,
    double inertia,
    double exhaustPower,
    double dt)
{
    // Calculate acceleration based on available power
    double rpmDelta = targetRPM - currentRPM;

    // Time constant based on inertia
    double timeConstant = inertia * 100000.0; // Empirical scaling

    // First-order lag response
    double alpha = dt / (timeConstant + dt);
    double newRPM = currentRPM + alpha * rpmDelta;

    // Ensure non-negative
    return std::max(0.0, newRPM);
}

double ForcedInduction::calculateWastegatePosition(
    double currentBoost,
    double targetBoost,
    double wastegateSpring,
    bool hasBoostControl)
{
    if (hasBoostControl) {
        // Electronic boost control - PID-like response
        double error = currentBoost - targetBoost;
        double position = 0.5 + 5.0 * error; // Proportional control

        return std::min(std::max(position, 0.0), 1.0);
    } else {
        // Mechanical wastegate - opens based on spring pressure
        if (currentBoost < wastegateSpring) {
            return 0.0; // Closed
        } else {
            // Opens progressively above spring pressure
            double overboost = currentBoost - wastegateSpring;
            double position = std::min(overboost / 0.5, 1.0);
            return position;
        }
    }
}

double ForcedInduction::calculateSuperchargerParasiticLoss(
    double rpm,
    double boostPressure,
    double driveRatio,
    double efficiency)
{
    // Power required to drive supercharger
    // P = (mass flow * pressure rise) / (density * efficiency)

    double superchargerRPM = rpm * driveRatio;
    double pressureRise = boostPressure - ATMOSPHERIC_PRESSURE;

    // Approximation based on RPM and pressure
    double parasitic_kw = (superchargerRPM * pressureRise) / (1000000.0 * efficiency);

    // Typical supercharger consumes 5-20% of engine power depending on boost
    return std::min(parasitic_kw, 50.0);
}

double ForcedInduction::calculateSurgeMargin(
    double massFlow,
    double pressureRatio,
    double compressorSize)
{
    // Surge occurs at low mass flow and high pressure ratio
    // Simplified surge line model

    double surgeMassFlow = compressorSize * 0.1 * std::pow(pressureRatio, 0.5);
    double surgeMargin = (massFlow - surgeMassFlow) / surgeMassFlow;

    return surgeMargin;
}

} // namespace EngineSimulator
