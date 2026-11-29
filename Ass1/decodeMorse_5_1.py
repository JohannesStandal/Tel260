
import pandas as pd
import numpy as np

# Parameters
THRESHOLD = 600
FS = 5000

UNIT_TIME_MS = 50
SAMPLES_PER_UNIT = 250


# Timing thresholds
LONG_PULSE_THRESHOLD = 125 # signal on for more than 100ms 

NEW_LETTER_THRESHOLD = 120 # signal off for more than 100ms is a new character 
NEW_WORD_THRESHOLD   = 200 # signal off for more than 400ms is a new word


# Morse code dictionary
MORSE = {
    ".-": "A", 
    "-...": "B", 
    "-.-.": "C",
    "-..": "D", 
    ".": "E", 
    "..-.": "F",
    "--.": "G", 
    "....": "H", 
    "..": "I",
    ".---": "J", 
    "-.-": "K", 
    ".-..": "L",
    "--": "M",
    "-.": "N",
    "---": "O",
    ".--.": "P", 
    "--.-": "Q", 
    ".-.": "R",
    "...": "S", 
    "-": "T", 
    "..-": "U",
    "...-": "V", 
    ".--": "W", 
    "-..-": "X",
    "-.--": "Y", 
    "--..": "Z",

    # Numbers
    "-----": "0", 
    ".----": "1", 
    "..---": "2",
    "...--": "3", 
    "....-": "4", 
    ".....": "5",
    "-....": "6", 
    "--...": "7", 
    "---..": "8",
    "----.": "9",

    # Special chars
    "--..--": ",",
    ".-.-.-": ".",
    ".----.": "'",
}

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

# Load data
df = pd.read_csv("Ass1/data/LDR_5.1_data.csv")

# Read columns
adc = df["ADC"].to_numpy()
time = df["time_s"].to_numpy()

# Apply median filter
filtered = filter(adc)

# Binary classification for on / off
binary = filtered >= THRESHOLD
changes = np.diff(binary, append=binary[0])


durations = np.diff(time[changes], prepend=binary[0]) 
state = binary[changes]

df = pd.DataFrame({
    "state": state,
    "duration_ms": durations * 1000
})

# Slice from longest duration. In my data the big gap comes at row 864
df = df.iloc[0:864]

# List and string to hold morse letters and final message
letters = []
current_letter = ""

# Loop over message data
for index, row in df.iterrows():
    state = row["state"]
    duration = row["duration_ms"]

    # If the signal is high it is either a dot or a dash
    if state:

        # Short pulse
        if duration < LONG_PULSE_THRESHOLD:
            current_letter += "."

        # Long pulse  
        else:
            current_letter += "-"

    # Signal is low
    else:
        # if it has been of for a while we can assume there is a new letter
        if NEW_LETTER_THRESHOLD <= duration :
            
            letters.append(current_letter)
            current_letter = ""

            # If it is off for even longer than we have reached the end of the message
            if duration >= NEW_WORD_THRESHOLD:
                letters.append(" ")

# Handle final letter
if current_letter:
    letters.append(current_letter)

# Decode
decoded = []

for letter in letters:
    if letter == " ":
        decoded.append(" ")
    else:
        decoded.append(MORSE.get(letter, "?"))

message = "".join(decoded)

print(message)
