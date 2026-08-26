# Heltec Dragy V1

Target: Heltec WiFi LoRa 32 V4 (standard V4, not V4 R8) with stock GNSS/L76K interface.

## Controls
- Short press USER button (GPIO0): next display page
- Long press (~1.2 s): reset current/last run
- Remain stationary for 2 seconds with a valid fix: arms automatically
- Accelerate past ~2 mph: starts run automatically

## Display pages
1. Live speed / state / GNSS rate
2. 0-30, 0-60, 0-100, 60-130 mph
3. 0-50, 0-100, 100-200 km/h
4. 60 ft, 330 ft, 1/8 mile, 1000 ft, 1/4 mile (trap speeds for 1/8 and 1/4)
5. Run state, distance, peak speed, approximate slope
6. GNSS diagnostics

## GNSS hardware configuration
Based on Heltec's standard V4 factory example:
- VGNSS_CTRL GPIO34, active LOW
- GNSS reset GPIO42, HIGH to release
- UART RX GPIO39 / TX GPIO38
- 9600 baud
- PPS GPIO41 reserved/configured as input

## Important V1 limitations
This is first-hardware-test firmware. Timing uses GNSS speed samples and interpolation; distance uses trapezoidal integration of GNSS ground speed. It has not yet been validated against a Dragy or other calibrated timing system. Altitude-derived slope is approximate and should not be treated as Dragy's official validation algorithm.

If the board is a V4 R8, do not flash this unchanged: the GNSS power/reset pin arrangement differs.
