# astral-overlay

<div align="center">

![Astral Overlay pin table](assets/astral_overlay.png)

</div>

## Build

```sh
cmake -S . -B build                         # Debug (ASan + UBSan) by default
cmake --build build
./build/astral-overlay                      # the GUI (requires Qt 6)
./build/astral-overlay-cli                  # terminal monitor
```

Pass `-DASTRAL_BUILD_GUI=OFF` to skip the GUI if you don't have Qt 6,
or `-DASTRAL_BUILD_MONITOR=OFF` to skip the monitor daemon.

## Install

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build build
cmake --install build
```

Everything installs under your home directory: the three binaries to
`~/.local/bin`, the app menu entry for the GUI, the systemd user unit to
`~/.local/share/systemd/user` (where systemd finds it automatically), and
the udev rule to `~/.local/lib/udev/rules.d` — the rule itself still has to
be copied to `/etc/udev/rules.d` as root, see Daemon below.

Release build:

```sh
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
```

## Daemon

`astral-overlay-monitor` runs in the background, reads the pin currents
periodically, and sends a desktop notification when a pin draws too much or
the pins drift out of balance. It never writes to the card.

One-time setup:

```sh
sudo groupadd i2c
sudo cp udev/99-astral-overlay-i2c.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules && sudo udevadm trigger
sudo usermod -aG i2c $USER                    # log out and back in

systemctl --user daemon-reload
systemctl --user enable --now astral-overlay-monitor
```

Logs go to the journal: `journalctl --user -u astral-overlay-monitor`.

To update after a `git pull`:

```sh
cmake --build build
cmake --install build
systemctl --user restart astral-overlay-monitor
```

If the unit file or udev rule changed, `systemctl --user daemon-reload` or
copy the rule to `/etc/udev/rules.d` and
`sudo udevadm control --reload-rules && sudo udevadm trigger`.

## Layout

| Path       | Contents                                                       |
|------------|----------------------------------------------------------------|
| `inc/`     | Header files (`.hpp`)                                          |
| `src/`     | Source files (`.cpp`), frontends in `src/frontend/<platform>/` |
| `data/`    | Desktop entries and other app data                             |
| `assets/`  | Screenshots and images                                         |
| `tests/`   | Unit tests                                                     |
| `systemd/` | systemd user units                                             |
| `udev/`    | udev rules                                                     |
| root       | `CMakeLists.txt`, `.clang-format`, etc.                        |
