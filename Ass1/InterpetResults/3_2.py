
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt

# Load data
df = pd.read_csv("Ass1/data/LDR_3_2_measurement.csv")

time = df["time_s"].values
adc = df["ADC"].values

# Smooth signal slightly to reduce noise
adc_smooth = adc

rising = np.where(transitions == 1)[0] + 1
falling = np.where(transitions == -1)[0] + 1

rise_times = []
fall_times = []

# Rising response: 10% -> 90%
for start in rising:
    baseline = np.mean(adc_smooth[max(0, start-10):start])
    
    # Find next falling transition
    next_fall = falling[falling > start]
    end = next_fall[0] if len(next_fall) else len(adc)

    peak = np.max(adc_smooth[start:end])
    delta = peak - baseline

    if delta <= 0:
        continue

    t10 = np.where(adc_smooth[start:end] >= baseline + 0.1*delta)[0]
    t90 = np.where(adc_smooth[start:end] >= baseline + 0.9*delta)[0]

    if len(t10) and len(t90):
        rise_time = time[start + t90[0]] - time[start + t10[0]]
        rise_times.append(rise_time)

# Falling response: 90% -> 10%
for start in falling:
    baseline = np.mean(adc_smooth[max(0, start-10):start])

    # Find next rising transition
    next_rise = rising[rising > start]
    end = next_rise[0] if len(next_rise) else len(adc)

    trough = np.min(adc_smooth[start:end])
    delta = baseline - trough

    if delta <= 0:
        continue

    t90 = np.where(adc_smooth[start:end] <= baseline - 0.1*delta)[0]
    t10 = np.where(adc_smooth[start:end] <= baseline - 0.9*delta)[0]

    if len(t90) and len(t10):
        fall_time = time[start + t10[0]] - time[start + t90[0]]
        fall_times.append(fall_time)

# Results
print("Rising response times (10-90%):")
for i, t in enumerate(rise_times):
    print(f"  {i+1}: {t*1000:.3f} ms")

print("\nFalling response times (90-10%):")
for i, t in enumerate(fall_times):
    print(f"  {i+1}: {t*1000:.3f} ms")

if rise_times:
    print(f"\nMean rise time: {np.mean(rise_times)*1000:.3f} ms")

if fall_times:
    print(f"Mean fall time: {np.mean(fall_times)*1000:.3f} ms")

# Plot
plt.figure(figsize=(12, 5))
plt.plot(time, adc, alpha=0.4, label="Raw ADC")
plt.plot(time, adc_smooth, label="Smoothed ADC")


plt.xlabel("Time (s)")
plt.ylabel("ADC")
plt.title("Light sensor response")
plt.legend()
plt.grid()
plt.tight_layout()
plt.show()
