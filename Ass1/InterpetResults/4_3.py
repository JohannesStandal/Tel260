import matplotlib.pyplot as plt
import pandas as pd
import numpy as np

df = pd.read_csv("Ass1/data/LDR_4.3_data.csv")

# Create two dfs for visualisations
df_time = df.drop(columns="duty_cycle")
df_duty = df.drop(columns="time_s")

# Sort df duty in order to get 0-100 (data is mixed)
df_duty = df_duty.sort_values(by="duty_cycle")

# plot adc over time
time = df_time["time_s"]
adc_time = df_time["ADC"]

plt.title("ADC over time")
plt.plot(time, adc_time)
plt.xlabel("Seconds")
plt.ylabel("ADC value")
plt.show()

# plot adc from duty
duty = df_duty["duty_cycle"]
adc_duty = df_duty["ADC"]

plt.title("ADC reading from duty")
plt.plot(duty, adc_duty)
plt.xlabel("Duty percent")
plt.ylabel("ADC reading")
plt.show()


# Filter 
def filter(array):
    # Simple mean filter
    length = len(array)
    filtered = np.zeros(length)

    for i in range(length-2):
        # Avarage of the current measured value, and the two previous measured values
        v0 = array[i]
        v1 = array[i+1]
        v2 = array[i+2]

        avg = (v0 + v1 + v2) / 3

        filtered[i+2] = avg

    return filtered

# plot filtered adc values
adc_filtered = filter(adc_time)

plt.title("Filtered ADC over time")
plt.plot(time, adc_filtered)
plt.xlabel("Seconds")
plt.ylabel("ADC value")
plt.show()
