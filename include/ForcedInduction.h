#ifndef FORCED_INDUCTION_H
#define FORCED_INDUCTION_H

#include "EngineConfig.h"
#include "Constants.h"

namespace EngineSimulator {

class ForcedInduction {
public:
    /**
     * Calculate turbocharger boost pressure based on exhaust energy
     * @param exhaustMassFlow Exhaust mass flow in kg/s
     * @param exhaustTemp Exhaust temperature in K
     * @param rpm Engine RPM
     * @param turboRPM Current turbo RPM
     * @param turboInertia Turbo inertia in kg·m²
     * @param turboEfficiency Turbo efficiency (0-1)
     * @param wastegatePosition Wastegate position (0-1, 0=closed, 1=fully open)
     * @param dt Time step in seconds
     * @param outNewTurboRPM Output: new turbo RPM
     * @return Boost pressure in Pa (absolute)
     */
    static double calculateTurboBoost(
        double exhaustMassFlow,
        double exhaustTemp,
        double rpm,
        double turboRPM,
        double turboInertia,
        double turboEfficiency,
        double wastegatePosition,
        double dt,
        double& outNewTurboRPM
    );

    /**
     * Calculate supercharger boost pressure
     * @param rpm Engine RPM
     * @param driveRatio Supercharger drive ratio
     * @param displacement Supercharger displacement in m³/rev
     * @param efficiency Supercharger efficiency (0-1)
     * @return Boost pressure in Pa (absolute)
     */
    static double calculateSuperchargerBoost(
        double rpm,
        double driveRatio,
        double displacement,
        double efficiency
    );

    /**
     * Calculate compressor outlet temperature
     * @param inletTemp Inlet temperature in K
     * @param pressureRatio Pressure ratio (outlet/inlet)
     * @param efficiency Compressor efficiency (0-1)
     * @return Outlet temperature in K
     */
    static double calculateCompressorOutletTemp(
        double inletTemp,
        double pressureRatio,
        double efficiency
    );

    /**
     * Calculate intercooler effectiveness
     * @param inletTemp Inlet temperature in K
     * @param ambientTemp Ambient temperature in K
     * @param effectiveness Intercooler effectiveness (0-1)
     * @return Outlet temperature in K
     */
    static double calculateIntercoolerTemp(
        double inletTemp,
        double ambientTemp,
        double effectiveness
    );

    /**
     * Calculate turbo lag based on inertia and exhaust energy
     * @param currentRPM Current turbo RPM
     * @param targetRPM Target turbo RPM
     * @param inertia Turbo inertia in kg·m²
     * @param exhaustPower Available exhaust power in kW
     * @param dt Time step in seconds
     * @return New turbo RPM
     */
    static double calculateTurboSpoolRate(
        double currentRPM,
        double targetRPM,
        double inertia,
        double exhaustPower,
        double dt
    );

    /**
     * Calculate wastegate position based on boost control
     * @param currentBoost Current boost pressure in bar (gauge)
     * @param targetBoost Target boost pressure in bar (gauge)
     * @param wastegateSpring Wastegate spring pressure in bar
     * @param hasBoostControl Electronic boost control enabled
     * @return Wastegate position (0-1)
     */
    static double calculateWastegatePosition(
        double currentBoost,
        double targetBoost,
        double wastegateSpring,
        bool hasBoostControl
    );

    /**
     * Calculate parasitic power loss from supercharger
     * @param rpm Engine RPM
     * @param boostPressure Boost pressure in Pa (absolute)
     * @param driveRatio Supercharger drive ratio
     * @param efficiency Supercharger efficiency (0-1)
     * @return Power loss in kW
     */
    static double calculateSuperchargerParasiticLoss(
        double rpm,
        double boostPressure,
        double driveRatio,
        double efficiency
    );

    /**
     * Calculate compressor surge margin
     * @param massFlow Air mass flow in kg/s
     * @param pressureRatio Pressure ratio
     * @param compressorSize Compressor size factor
     * @return Surge margin (0-1, <0.2 indicates surge risk)
     */
    static double calculateSurgeMargin(
        double massFlow,
        double pressureRatio,
        double compressorSize
    );
};

} // namespace EngineSimulator

#endif // FORCED_INDUCTION_H
