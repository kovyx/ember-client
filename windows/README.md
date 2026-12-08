# Ember for Windows

`sh windows/build.sh` makes `build/win/EmberSetup.exe` (setup, launcher and client in one file). Needs mingw-w64 and Python.
Works with Minecraft for Windows 1.21.120 or newer.

## Turning on the Microsoft sign-in

The ownership check needs your own app ID, approved by Mojang:

1. On https://entra.microsoft.com open **App registrations > New registration**. Choose **Personal Microsoft accounts only**. Microsoft may ask for a free Azure account first.
2. In the new app open **Authentication** and turn on **Allow public client flows**.
3. Send the **Application (client) ID** to Mojang for approval: https://aka.ms/mce-reviewappid
4. Build with it: `EMBER_MS_CLIENT_ID=your-id sh windows/build.sh`

The ID is not a secret. Without one, the launcher says that sign-in isn't set up and opens Microsoft Store for installing.

## Tests

`windows/test/` runs everything under Wine with a stand-in for Minecraft (`run.sh`, `play.sh`) and for Microsoft's servers (`signin.sh`).
