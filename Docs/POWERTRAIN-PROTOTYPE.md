# Powertrain prototype model

`UCRPowertrainModelComponent` provides a configurable engine torque curve, throttle response, clutch engagement, forward gear ratios, final drive and drivetrain efficiency. It broadcasts RPM, selected gear and estimated output torque every tick.

## Integration boundary
This component is a standalone model/telemetry source. It does not yet read wheel speed, calculate vehicle speed, implement a torque converter, simulate gear synchronizers, or feed torque into Chaos Vehicles. A vehicle Blueprint or dedicated drivetrain adapter must connect its output to the actual wheel/vehicle physics.

## Initial tuning values
- Idle: 850 RPM
- Redline: 6500 RPM
- Peak torque: 320 Nm
- Six forward ratios and one neutral state
- Final drive: 3.42
- Efficiency: 0.88

These are generic prototype values, not specifications for a real vehicle.

## Validation
Check that throttle changes RPM smoothly, shifting changes output torque, neutral produces zero wheel torque, clutch disengagement removes output torque, and invalid/empty ratio arrays do not crash the component. Tune using measured vehicle data before connecting to Chaos Vehicles.