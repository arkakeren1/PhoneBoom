# Phone Boom

An interactive 2D cartoon animation for Windows, written in C++ (Win32 + GDI+).
Pick a phone, heat its processor from 20 to 120 °C and see what happens.

## Phones
- **BLAZE, VOLT, VIPER**: explode, and the parts bounce around the screen
- **FROST**: cools itself down instead of exploding
- **INFERNO**: spews fire that fades as it cools down

## Controls
- **Start test**: open the phone picker
- **Slider** or **← →**: change the temperature
- **II**: pause
- **Reset phone** or **R**: start over
- **‹ Phones**: choose another phone

## Build (MinGW)
    g++ phone_boom.cpp -o PhoneBoom.exe -O2 -static -mwindows -lgdiplus -lgdi32

All phones and names are fictional. This is a cartoon, not a real thermal simulation.
