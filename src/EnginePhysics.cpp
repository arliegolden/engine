#include "EnginePhysics.h"
#include <cmath>
#include <algorithm>

namespace EngineSimulator {

double EnginePhysics::calculateAirMassFlow(
    double displacement,
    double rpm,
    double volumetricEfficiency,
    double manifoldPressure,
    double manifoldTemp)
{
    // Convert displacement to m³
    double displacementM3 = displacement * LITER_TO_M3;

    // Calculate volume flow rate (m³/s)
    // For 4-stroke engine: intake stroke occurs every 2 revolutions
    double volumeFlowRate = (displacementM3 * rpm) / (2.0 * 60.0) * volumetricEfficiency;

    // Use ideal gas law to get mass flow: m_dot = (P * V_dot) / (R_specific * T)
    // R_specific = R / M (specific gas constant)
    double R_specific = GAS_CONSTANT / AIR_MOLAR_MASS;
    double massFlow = (manifoldPressure * volumeFlowRate) / (R_specific * manifoldTemp);

    return massFlow;
}

double EnginePhysics::calculateVolumetricEfficiency(
    double rpm,
    double peakTorqueRPM,
    double baseVE,
    bool hasVVT)
{
    // VE curve is typically bell-shaped, peaking around peak torque RPM
    // Model as a gaussian-like curve

    double rpmRatio = rpm / peakTorqueRPM;

    // Basic VE curve (drops off at high and low RPM)
    double normalizedVE = baseVE * std::exp(-0.3 * std::pow(rpmRatio - 1.0, 2.0));

    // VVT improves VE across broader RPM range
    if (hasVVT) {
        // VVT reduces the falloff at high RPM
        double vvtBonus = 0.05 * (1.0 - std::exp(-0.1 * std::pow(rpmRatio - 1.2, 2.0)));
        normalizedVE += vvtBonus;
    }

    // Account for losses at very low RPM (poor scavenging)
    if (rpm < 1000.0) {
        normalizedVE *= 0.6 + 0.4 * (rpm / 1000.0);
    }

    // Clamp to realistic values
    return std::min(std::max(normalizedVE, 0.3), 1.1);
}

double EnginePhysics::calculateIMEP(
    double airMass,
    double fuelMass,
    double displacement,
    double compressionRatio,
    double efficiency)
{
    // Calculate energy released from combustion
    double fuelEnergy = fuelMass * FUEL_ENERGY_DENSITY * efficiency;

    // IMEP = Work per cycle / Displacement
    // Account for compression ratio effect on thermal efficiency
    double gamma = 1.35; // Approximate for air-fuel mixture
    double thermalEff = 1.0 - std::pow(1.0 / compressionRatio, gamma - 1.0);

    // Boost thermal efficiency for modern engines with better combustion (more modest)
    thermalEff *= 1.1;  // Modern direct injection and combustion design (reduced from 1.25)

    // Effective work
    double indicatedWork = fuelEnergy * thermalEff;

    // IMEP (modest boost to account for real-world optimization)
    double imep = indicatedWork / displacement * 1.05;  // Reduced from 1.2

    return imep;
}

double EnginePhysics::calculateBMEP(
    double imep,
    double rpm,
    double frictionCoeff,
    double pumpingLoss)
{
    // Calculate FMEP (friction mean effective pressure)
    // Friction increases with RPM (approximately quadratic)
    double fmep = frictionCoeff * 100000.0 * (1.0 + 0.0001 * rpm + 0.00000001 * rpm * rpm);

    // Pumping losses
    double pmep = pumpingLoss * 50000.0;

    // BMEP = IMEP - FMEP - PMEP
    double bmep = imep - fmep - pmep;

    return std::max(bmep, 0.0);
}

double EnginePhysics::calculateTorque(double bmep, double displacement)
{
    // Torque = (BMEP * Displacement) / (2 * pi)
    // For 4-stroke: Torque = (BMEP * Vd) / (4 * pi)
    double torque = (bmep * displacement) / (4.0 * PI);

    return torque;
}

double EnginePhysics::calculatePower(double torque, double rpm)
{
    // Power = Torque * Angular velocity
    // P (kW) = T (N·m) * ω (rad/s) / 1000
    double omega = rpm * RPM_TO_RAD_S;
    double power = (torque * omega) / 1000.0;

    return power;
}

double EnginePhysics::calculateFMEP(
    double rpm,
    double bore,
    double stroke,
    int cylinders)
{
    // Chen-Flynn friction model
    // FMEP = C1 + C2 * Vp + C3 * Vp^2
    // Where Vp is mean piston speed

    // Mean piston speed (m/s)
    double meanPistonSpeed = 2.0 * (stroke / 1000.0) * (rpm / 60.0);

    // Empirical coefficients (reduced for modern low-friction engines)
    double C1 = 35000.0;  // Pa (reduced from 48000)
    double C2 = 1800.0;   // Pa·s/m (reduced from 2400)
    double C3 = 90.0;     // Pa·s²/m² (reduced from 120)

    double fmep = C1 + C2 * meanPistonSpeed + C3 * meanPistonSpeed * meanPistonSpeed;

    // Adjust for number of cylinders (more cylinders = more friction, but less than before)
    fmep *= (1.0 + 0.02 * (cylinders - 4));

    return fmep;
}

double EnginePhysics::calculatePMEP(
    double throttlePosition,
    double rpm,
    double manifoldPressure)
{
    // Pumping losses are higher at low throttle positions (high vacuum)
    double vacuumPressure = ATMOSPHERIC_PRESSURE - manifoldPressure;

    // PMEP increases with vacuum and RPM
    double pmep = vacuumPressure * (1.0 - throttlePosition) * 0.5;

    // Add RPM-dependent component
    pmep += 5000.0 * (rpm / 7000.0);

    return pmep;
}

double EnginePhysics::calculateThermalEfficiency(
    double compressionRatio,
    FuelType fuelType,
    double lambda)
{
    double gamma = getGamma(fuelType);

    // Otto cycle thermal efficiency
    double ottoEfficiency = 1.0 - std::pow(1.0 / compressionRatio, gamma - 1.0);

    // Adjust for air-fuel ratio (peak efficiency near stoichiometric)
    double lambdaFactor = 1.0 - 0.15 * std::pow(lambda - 1.0, 2.0);

    // Real engines achieve about 80-85% of theoretical Otto efficiency
    double realEfficiency = ottoEfficiency * lambdaFactor * 0.82 * COMBUSTION_EFFICIENCY;

    return std::min(std::max(realEfficiency, 0.15), 0.45);
}

double EnginePhysics::calculateBSFC(double power, double fuelMassFlow)
{
    if (power <= 0.001) return 0.0;

    // BSFC = fuel mass flow / power
    // Convert to g/kWh
    double bsfc = (fuelMassFlow * 3600.0 * 1000.0) / power;

    return bsfc;
}

double EnginePhysics::calculateHeatRejection(
    double fuelPower,
    double brakePower,
    double coolingEfficiency)
{
    // Heat rejection = (Fuel energy - Brake power - Exhaust energy)
    // Approximate: about 30-35% goes to cooling, 30-35% to exhaust

    double wastedHeat = fuelPower - brakePower;
    double heatToCooling = wastedHeat * 0.35 * coolingEfficiency;

    return heatToCooling;
}

double EnginePhysics::calculateExhaustGasTemp(
    double manifoldTemp,
    double compressionRatio,
    double lambda,
    double load)
{
    // EGT depends on combustion temperature and expansion

    // Combustion temperature (simplified)
    double combustionTemp = manifoldTemp * std::pow(compressionRatio, 0.35) * (1.0 + 1.5 * load);

    // Adjust for lambda (lean runs cooler)
    double lambdaFactor = 1.0 + 0.15 * (lambda - 1.0);
    combustionTemp /= lambdaFactor;

    // After expansion through exhaust stroke
    double gamma = 1.33;
    double exhaustTemp = combustionTemp / std::pow(compressionRatio, gamma - 1.0);

    // Realistic EGT range: 500K - 1200K
    return std::min(std::max(exhaustTemp, 500.0), 1500.0);
}

double EnginePhysics::getGamma(FuelType fuelType)
{
    switch (fuelType) {
        case FuelType::DIESEL:
            return 1.35;
        case FuelType::E85:
            return 1.32;
        case FuelType::METHANOL:
            return 1.30;
        default: // Gasoline
            return 1.33;
    }
}

double EnginePhysics::getFuelEnergyDensity(FuelType fuelType)
{
    switch (fuelType) {
        case FuelType::DIESEL:
            return 43.1e6;      // J/kg
        case FuelType::E85:
            return 28.9e6;      // J/kg
        case FuelType::METHANOL:
            return 19.9e6;      // J/kg
        case FuelType::GASOLINE_98:
            return 44.5e6;      // J/kg
        default: // Regular gasoline
            return 44.0e6;      // J/kg
    }
}

} // namespace EngineSimulator
