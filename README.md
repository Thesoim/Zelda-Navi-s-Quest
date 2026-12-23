<div align="center">

![Zelda Navi's Quest Android Banner](docs/images/banner.jpg)

<img src="docs/images/divider.svg" width="720" alt="">

### Zelda Navi's Quest — Android Port

**The original C++ adventure rebuilt for Android with a native engine touch controls and gamepad support**

[![Release](https://img.shields.io/badge/Release-v1.0.0-2ea44f?style=for-the-badge)](https://github.com/Thesoim/Zelda-Navi-s-Quest/releases)
[![Android](https://img.shields.io/badge/Android-5.0%2B%20API%2021-3DDC84?style=for-the-badge&logo=android&logoColor=white)](https://developer.android.com)
[![Architecture](https://img.shields.io/badge/ARM64%20%7C%20ARM32-arm64--v8a%20%C2%B7%20armeabi--v7a-f5c542?style=for-the-badge)](https://developer.android.com/ndk/guides/abis)
[![Telegram](https://img.shields.io/badge/Telegram-%40thesoim-2AABEE?style=for-the-badge&logo=telegram&logoColor=white)](https://t.me/thesoim)

<img src="docs/images/feature-native.svg" width="180" alt="Native engine"> <img src="docs/images/feature-touch.svg" width="180" alt="Touch controls"> <img src="docs/images/feature-gamepad.svg" width="180" alt="Gamepad support">

</div>

## About

Zelda Navi's Quest is a complete fan made adventure built on the original C++ engine by Vincent Jouillat This release brings the full game to Android by compiling the original source with the Android NDK on SDL2 It is a true native port with no emulator and no wrapper layer Every graphic sound map and dialogue from the original release is preserved exactly as designed

The experience stays faithful to the classic 4:3 picture The game world is centered on modern landscape screens with the sides reserved for touch controls Notch safe areas are respected and the display filter offers a sharp mode by default with an optional pixel perfect mode

## Languages and Technologies

<div align="center">
<img src="https://img.shields.io/badge/C%2B%2B-Original%20Game%20Engine-00599C?style=for-the-badge&logo=cplusplus&logoColor=white" alt="C plus plus">
<img src="https://img.shields.io/badge/Java-Android%20Layer%20%7C%20SDL%20Activity-ED8B00?style=for-the-badge&logo=openjdk&logoColor=white" alt="Java">
<img src="https://img.shields.io/badge/C-SDL%20Compatibility%20Layer-555555?style=for-the-badge&logo=c&logoColor=white" alt="C">
<img src="https://img.shields.io/badge/Python-Tools%20%7C%20Arabic%20Text%20Generator-3776AB?style=for-the-badge&logo=python&logoColor=white" alt="Python">
<img src="https://img.shields.io/badge/CMake-Native%20Build-064F8C?style=for-the-badge&logo=cmake&logoColor=white" alt="CMake">
<img src="https://img.shields.io/badge/Gradle-Android%20Build-02303A?style=for-the-badge&logo=gradle&logoColor=white" alt="Gradle">
<img src="https://img.shields.io/badge/SDL2-2.32.10%20%7C%20Image%20%7C%20Mixer-0d2417?style=for-the-badge" alt="SDL2">
<img src="https://img.shields.io/badge/Shell-Test%20Scripts-4EAA25?style=for-the-badge&logo=gnu-bash&logoColor=white" alt="Shell">
</div>

C++ powers the complete original game including the engine renderer audio scenes enemies items and the SDL 1.2 to SDL2 compatibility layer Java runs the Android activity and SDL host on the platform side C supports the low level SDL headers and vendored components Python drives the offline tools for Arabic text generation font rasterization and port asset preparation CMake builds every native library with the NDK Gradle assembles the APK and generates the assets manifest and Shell scripts run the headless Linux test harness

## Screenshots

<div align="center">
<img src="docs/images/screenshot-title.png" width="440" alt="Title artwork from the game">
<img src="docs/images/screenshot-ending.png" width="440" alt="Ending artwork from the game">
<br>
<img src="docs/images/screenshot-intro-castle.png" width="300" alt="Intro cutscene at the castle">
<img src="docs/images/screenshot-intro-tavern.png" width="300" alt="Intro cutscene in the tavern">
<img src="docs/images/screenshot-intro-beach.png" width="300" alt="Intro cutscene on the beach">
</div>

## Features

A full touch overlay appears only during real gameplay and hides automatically in menus cutscenes and when a gamepad is connected The left stick moves Link in eight directions while dedicated buttons handle the sword selected item grab action talk run and Navi abilities Menus support tap to confirm and drag to move the cursor with the Android back button acting as Escape

USB and Bluetooth gamepads are fully supported with the same logical layout as the original handheld build The original three slot save system is kept intact and an optional autosave protects progress whenever the app moves to the background Game text is available in French English and Arabic with first launch language following the phone language

## Build

Open the project folder in Android Studio Koala or newer and sync with Gradle The required toolchain is JDK 17 Android SDK 34 NDK 26.3.11579264 and CMake 3.22.1 Run the app on an ARM64 or ARM32 device or build from the terminal with `./gradlew assembleDebug` All native libraries are vendored inside the project so no extra download is needed beyond the Android toolchain

## Credits

Original game by Vincent Jouillat with the original team credited in the license file This Android port is by The Soim Port notes and the full list of source changes are documented in PORT_NOTES.md and patches/android-port.diff Third party components are listed in THIRD_PARTY.md

<div align="center">
<img src="docs/images/divider.svg" width="720" alt="">
<br>
<b>Port by The Soim</b> · Release v1.0.0 · Package thesoim.zelda.navis.quest
<br>
<a href="https://t.me/thesoim">Telegram @thesoim</a>
</div>
