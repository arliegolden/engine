#ifndef ENGINE_PHYSICS_H
#define ENGINE_PHYSICS_H

#include "EngineConfig.h"
#include "Constants.h"
#include <cmath>

namespace EngineSimulator {

class EnginePhysics {
public:
    /**
     * Calculate theoretical air mass flow into cylinder
     * @param displacement Engine displacement in liters
     * @param rpm Engine speed in RPM
     * @param volumetricEfficiency Volumetric efficiency (0-1)
     * @param manifoldPressure Intake manifold absolute pressure in Pa
     * @param manifoldTemp Intake manifold temperature in K
     * @return Air mass flow in kg/s
     */
    static double calculateAirMassFlow(
        double displacement,
        double rpm,
        double volumetricEfficiency,
        double manifoldPressure,
        double manifoldTemp
    );

    /**
     * Calculate volumetric efficiency based on RPM and engine characteristics
     * @param rpm Current RPM
     * @param peakTorqueRPM RPM at peak torque
     * @param baseVE Base volumetric efficiency
     * @param hasVVT Variable valve timing enabled
     * @return Volumetric efficiency (0-1)
     */
    static double calculateVolumetricEfficiency(
        double rpm,
        double peakTorqueRPM,
        double baseVE,
        bool hasVVT
    );

    /**
     * Calculate indicated mean effective pressure (IMEP)
     * @param airMass Mass of air per cycle in kg
     * @param fuelMass Mass of fuel per cycle in kg
     * @param displacement Displacement in m³
     * @param compressionRatio Compression ratio
     * @param efficiency Combustion efficiency
     * @return IMEP in Pa
     */
    static double calculateIMEP(
        double airMass,
        double fuelMass,
        double displacement,
        double compressionRatio,
        double efficiency
    );

    /**
     * Calculate brake mean effective pressure (BMEP) accounting for friction
     * @param imep Indicated mean effective pressure in Pa
     * @param rpm Engine speed in RPM
     * @param frictionCoeff Friction coefficient
     * @param pumpingLoss Pumping loss factor
     * @return BMEP in Pa
     */
    static double calculateBMEP(
        double imep,
        double rpm,
        double frictionCoeff,
        double pumpingLoss
    );

    /**
     * Calculate torque from BMEP
     * @param bmep Brake mean effective pressure in Pa
     * @param displacement Displacement in m³
     * @return Torque in N·m
     */
    static double calculateTorque(double bmep, double displacement);

    /**
     * Calculate power from torque and RPM
     * @param torque Torque in N·m
     * @param rpm Engine speed in RPM
     * @return Power in kW
     */
    static double calculatePower(double torque, double rpm);

    /**
     * Calculate friction mean effective pressure (FMEP)
     * @param rpm Engine speed in RPM
     * @param bore Bore in mm
     * @param stroke Stroke in mm
     * @param cylinders Number of cylinders
     * @return FMEP in Pa
     */
    static double calculateFMEP(
        double rpm,
        double bore,
        double stroke,
        int cylinders
    );

    /**
     * Calculate pumping mean effective pressure (PMEP)
     * @param throttlePosition Throttle position (0-1)
     * @param rpm Engine speed in RPM
     * @param manifoldPressure Manifold pressure in Pa
     * @return PMEP in Pa
     */
    static double calculatePMEP(
        double throttlePosition,
        double rpm,
        double manifoldPressure
    );

    /**
     * Calculate thermal efficiency based on compression ratio and conditions
     * @param compressionRatio Compression ratio
     * @param fuelType Fuel type
     * @param lambda Air-fuel ratio lambda (1.0 = stoichiometric)
     * @return Thermal efficiency (0-1)
     */
    static double calculateThermalEfficiency(
        double compressionRatio,
        FuelType fuelType,
        double lambda
    );

    /**
     * Calculate brake specific fuel consumption (BSFC)
     * @param power Power output in kW
     * @param fuelMassFlow Fuel mass flow in kg/s
     * @return BSFC in g/kWh
     */
    static double calculateBSFC(double power, double fuelMassFlow);

    /**
     * Calculate heat rejection to cooling system
     * @param fuelPower Power from fuel combustion in kW
     * @param brakePower Brake power output in kW
     * @param coolingEfficiency Cooling system efficiency (0-1)
     * @return Heat rejection in kW
     */
    static double calculateHeatRejection(
        double fuelPower,
        double brakePower,
        double coolingEfficiency
    );

    /**
     * Calculate exhaust gas temperature
     * @param manifoldTemp Intake manifold temperature in K
     * @param compressionRatio Compression ratio
     * @param lambda Air-fuel ratio lambda
     * @param load Engine load (0-1)
     * @return Exhaust gas temperature in K
     */
    static double calculateExhaustGasTemp(
        double manifoldTemp,
        double compressionRatio,
        double lambda,
        double load
    );

    /**
     * Get gamma (heat capacity ratio) for fuel type
     * @param fuelType Fuel type
     * @return Gamma value
     */
    static double getGamma(FuelType fuelType);

    /**
     * Get fuel energy density
     * @param fuelType Fuel type
     * @return Energy density in J/kg
     */
    static double getFuelEnergyDensity(FuelType fuelType);
};

} // namespace EngineSimulator

#endif // ENGINE_PHYSICS_H
