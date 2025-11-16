#ifndef CONSTANTS_H
#define CONSTANTS_H

namespace EngineSimulator {

// Physical constants
constexpr double PI = 3.14159265358979323846;
constexpr double GAS_CONSTANT = 8.314;              // J/(mol·K) - Universal gas constant
constexpr double AIR_MOLAR_MASS = 0.02897;          // kg/mol
constexpr double FUEL_MOLAR_MASS = 0.114;           // kg/mol (approximation for gasoline)
constexpr double STOICHIOMETRIC_RATIO = 14.7;       // Air-fuel ratio for gasoline
constexpr double ATMOSPHERIC_PRESSURE = 101325.0;    // Pa
constexpr double AMBIENT_TEMPERATURE = 298.15;       // K (25°C)
constexpr double FUEL_ENERGY_DENSITY = 44.0e6;      // J/kg (gasoline lower heating value)
constexpr double GRAVITY = 9.81;                     // m/s²

// Conversion factors
constexpr double KW_TO_HP = 1.34102;                // Kilowatts to horsepower
constexpr double NM_TO_LBFT = 0.737562;             // Newton-meters to pound-feet
constexpr double LITER_TO_M3 = 0.001;               // Liters to cubic meters
constexpr double RPM_TO_RAD_S = PI / 30.0;          // RPM to radians per second
constexpr double BAR_TO_PA = 100000.0;              // Bar to Pascals

// Engine efficiency factors
constexpr double MECHANICAL_EFFICIENCY = 0.85;       // Typical mechanical efficiency
constexpr double COMBUSTION_EFFICIENCY = 0.95;       // Combustion efficiency

} // namespace EngineSimulator

#endif // CONSTANTS_H
