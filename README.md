# Plants vs. Zombies — PortMaster

A Linux port of **Plants vs. Zombies GOTY** based on [PvZ-Portable](https://github.com/wszqkzqk/PvZ-Portable), adapted and optimized for Linux handheld gaming devices through [PortMaster](https://portmaster.games/).

This fork focuses on controller support, reduced memory usage, portability across Linux environments, and integration with the PortMaster ecosystem.

> **Status:** Release build submitted to PortMaster and has 10k+ downloads: [Download here](https://portmaster.games/port/?name=pvz_portable)

## Features

### Full controller support

The port provides controller support throughout the game, including menus, gameplay, minigames, and the Zen Garden.

Two cursor modes are used depending on the current game context:

* **UI mode** — Used in menus and cutscenes. The original-style PvZ cursor can be moved using either joystick or the D-pad.
* **Lawn mode** — Used during gameplay. The cursor moves smoothly within the lawn and snaps to the nearest plant tile when input is released. A yellow indicator makes the currently selected tile easy to identify.

The same system works in the Zen Garden, including when selecting plants that are not arranged on a conventional grid.

### Controller layout

| Button       | Action                                                                                        |
| --------------| -----------------------------------------------------------------------------------------------|
| A            | Click/place plant                                                                             |
| B            | Grab shovel/cancel shovel                                                                     |
| X            | Whack a zombie in the minigame of the same name / pull the lever in the slot machine minigame |
| Select       | Pause game                                                                                    |
| DPAD         | Move virtual cursor                                                                           |
| Any joystick | Move virtual cursor                                                                           |
| L1           | Select previous seed packet                                                                   |
| R1           | Select next seed packet                                                                       |

The X button is used for context-specific actions, such as whacking zombies in **Whack a Zombie** or pulling the lever in the **Slot Machine**.

An in-game configuration menu provides additional options:

* Cursor speed
* Whether L3 toggles 2× speed
* D-pad behavior: one input per tile or smooth movement

### Performance Optimizations

* Several O(N*M) operations (such as Board::GetFlowerPotAt) have been changed by O(1) equivalents by using caches.

* The slow C RNG calls have been replaced by fast PRNG calls. Especially for particle effects which used to consume a lot of CPU time.

### Lightweight image loading

The original image loading implementation based on `libpng` and `libjpeg` was replaced with a lightweight `stb_image` implementation.

This also enables memory-to-texture image loading, which is used by the custom controller cursor graphics.

### Linux portability

The port targets the minimum common environment supported by the relevant Linux handheld devices.

During development, the upstream repository was brought up to date, which introduced dependencies on newer C++ features and a newer GLIBC than the target environment allowed.

Where necessary, incompatible functionality was replaced with smaller implementations that remain compatible with the supported environment.

### Debugging and sanitizers

Development made extensive use of AddressSanitizer and ThreadSanitizer.

This uncovered and helped resolve a number of memory-management and threading issues in the port.

The PortMaster community also reported additional issues across different devices and environments, which were investigated and fixed during testing.

## Compatibility

The port has been tested across the major Linux handheld CFWs:

* [x] AmberELEC
* [x] ArkOS
* [x] ROCKNIX
* [x] muOS

It has also been tested at the following resolutions:

* [x] 480×320
* [x] 640×480
* [x] 720×720 — RGB30
* [x] Higher resolutions, including 1280×720

All Adventure Mode levels, Puzzle levels, and Survival levels have been tested.

The Zen Garden and minigames have also been tested with the controller system.

## Required game files

This project does **not** contain the original Plants vs. Zombies game assets.

You must provide the following files from a legally obtained copy of **Plants vs. Zombies GOTY**:

```text
main.pak
properties/
```

The port has currently been tested using the **Steam version of Plants vs. Zombies GOTY**.

## Building locally

A Linux build can be run using:

```bash
./run.sh
```

A suitable Clang and CMake development environment is required.

## Building for PortMaster

PortMaster builds are handled by the provided build and packaging scripts.

With Docker installed, it should be as simple as:

```bash
./docker_build.sh
```

And then to install to a DarkOS device directly: (if you have any)

```bash
./send_darkos.sh
```

Building hasn't been tested in other devices other than mine. So please feel free to let me know if there is any issues.

## PortMaster integration

The project uses PortMaster tooling and packaging conventions to integrate with the existing ecosystem, including the required GPTK configuration.

## Acknowledgements

A huge thank you to the **PortMaster community and maintainers** for testing the port across different devices and CFWs, reporting bugs, helping investigate compatibility issues, and providing guidance throughout the integration process.

Without that testing and feedback, getting the port working reliably across such a wide range of Linux handhelds would have been considerably more difficult. Thank you all! :D

## Disclaimer

Plants vs. Zombies and its original game assets are property of their respective copyright holders.

This project is based on the open-source **PvZ-Portable** project and does not distribute the original copyrighted game assets. You must provide the required game files from your own legally obtained copy.

## License

See the original PvZ-Portable project and the license files included in this repository for applicable licensing information.
