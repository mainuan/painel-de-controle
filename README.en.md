<div align="center">

<img src="https://raw.githubusercontent.com/mainuan/.github/main/profile/assets/mainuan-logo.svg" width="96" alt="Mainuan logo">

# Painel de Controle

A visual control panel for KDE Plasma: click the part of the computer you want to configure.

[![CI](https://github.com/mainuan/painel-de-controle/actions/workflows/ci.yml/badge.svg)](https://github.com/mainuan/painel-de-controle/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/mainuan/painel-de-controle)](https://github.com/mainuan/painel-de-controle/releases/latest)
[![License](https://img.shields.io/github/license/mainuan/painel-de-controle)](LICENSE)
![Platform](https://img.shields.io/badge/Kubuntu%2026.04%20%7C%20Plasma%206.6-1d99f3)

[Português](README.md) · **English**

</div>

---


## About

Painel de Controle ("Control Panel") detects whether it is running on a desktop computer or a notebook and displays the matching device map. The side list prioritizes Monitor, Microphones and speakers, Network and Internet/Wi-Fi, Keyboard, Printers and Bluetooth, in that order. Remaining settings follow alphabetically. Clicking the monitor illustration opens the full System Settings directly on the main display page (`kcm_kscreen`). Other illustration hotspots and sidebar entries open their related Plasma modules through `kcmshell6`, so the Monitor sidebar entry retains its grouped module behaviour. The Webcam entry starts `guvcview`. **Advanced Mode** opens the full System Settings.

## Features

- Shortcuts to mouse, keyboard, touchpad, audio, date and time, network, monitor, power, printers, removable storage, Bluetooth, digital cameras and webcam settings.
- The single Monitor entry groups display configuration, Night Light and Gamma in that order. Touchscreen and graphics-tablet settings remain part of Monitor and are included only when matching hardware and the relevant KDE module are detected; the tablet module follows the Wayland or X11 session.
- The panel hides while a settings window is open and returns when it closes.
- Keyboard shortcut **Meta+I**.

## Installation

Preinstalled on the Mainuan ISO. To install manually, download the `mainuan-painel-de-controle` package and `SHA256SUMS` from the [latest release](https://github.com/mainuan/painel-de-controle/releases/latest):

```bash
sha256sum --check --ignore-missing SHA256SUMS
sudo apt install ./mainuan-painel-de-controle_1.1.4_amd64.deb
```

## Usage

Run `painel-controle` (no options) or open **Control Panel** from the menu. Manual page: `man painel-controle`.

## Technical information

| Item | Value |
|---|---|
| Language | C++17 |
| Toolkit | Qt 6 Widgets, KF6 KI18n, qmake6 |
| Base | Kubuntu 26.04 LTS, KDE Plasma 6.6 |
| Package | `mainuan-painel-de-controle` (Debian, `amd64`); executable `painel-controle` |

## Build and test

```bash
mkdir build && cd build
qmake6 ../PainelControle.pro && make -j2
cd .. && QT_QPA_PLATFORM=offscreen tests/run-i18n-tests.sh "$PWD/build/tests"
dpkg-buildpackage -us -uc -b
```

Full CI sequence: [`.github/workflows/ci.yml`](.github/workflows/ci.yml).

## Translations

33 languages, English as the source language. See [docs/i18n/README.md](docs/i18n/README.md).

## Contributing

Use [Issues](https://github.com/mainuan/painel-de-controle/issues) and pull requests to `main`.

## Credits

Natanael Barbosa Santos ([@natanael-art](https://github.com/natanael-art)), author; Rafael Ruscher ([@ruscher](https://github.com/ruscher)), translation, Debian packaging and maintenance.

## License

GNU General Public License, version 2 (GPL-2.0). Full text in [`LICENSE`](LICENSE).
