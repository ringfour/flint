# flint

**flint** lets you run GPU-accelerated Linux containers on Apple Silicon Macs using Docker and Docker Compose.

Open RViz alongside your editor, run a MuJoCo simulation headless, or test a CAN application without plugging in a USB adapter. Flint builds on [Lighter](https://github.com/fieldwork-ai/lighter) and adds Apple GPU acceleration and SocketCAN to the Linux VM you already use.

## What flint helps with

- **Running graphical Linux apps** — Open Blender, RViz or your own OpenGL and Vulkan applications in individual XQuartz windows.
- **Rendering offscreen** — Use EGL for camera simulation and color and depth readback without opening a window.
- **Testing CAN software** — Send and receive Classic CAN and CAN FD frames inside a disposable container using virtual interfaces.
- **Keeping your Docker workflow** — Use the same Docker CLI, Compose files and `lighter` context for graphical and headless workloads.

## Philosophy

- **Keep application images portable.** Use distribution graphics packages wherever possible. Ubuntu compatibility packages are optional.
- **Make graphics opt-in.** Give GPU access to the containers that need it. Start the display relay only when you want a window.
- **Build on upstream projects.** Contribute changes back to Lighter, Mesa and virglrenderer so there's less for Flint to maintain over time.

---

## Quick Start

You'll need an Apple Silicon Mac running macOS 26+, XQuartz and a working local ARM64 Docker engine. Check the [source build prerequisites](docs/installation.md) before starting.

> [!WARNING]
> **Experimental preview.** Installation replaces the active Lighter runtime and interrupts running containers after you approve the switch. It reuses your existing data disk. Back up important data first. Live migration and rollback still need [qualification](RESULTS.md).

```bash
git clone https://github.com/ringfour/flint.git
cd flint

# Inspect the existing installation without changing it
./install.sh --plan

# Build from source, run the checks and review the switch
./install.sh

# Verify graphics and open your first OpenGL window
flint probe
flint start docker --context lighter compose run --rm graphics
```

You should see a window with three spinning gears. Check the probe output for **Zink**, **Venus** and your **Apple GPU**. A window rendered by llvmpipe is running on the CPU.

---

## Documentation

| Topic | What you'll find |
|---|---|
| [Installation](docs/installation.md) | Toolchain, Docker bootstrap, build-only mode and runtime replacement |
| [Graphics and XQuartz](docs/graphics.md) | Docker commands, display authentication, MIT-SHM and triangle benchmarks |
| [Ubuntu compatibility](docs/ubuntu.md) | Build the 24.04 and 26.04 base images or install the Mesa package |
| [SocketCAN](docs/socketcan.md) | Virtual CAN, namespace tests and USB adapter limitations |
| [Recovery and uninstall](docs/recovery.md) | Restore the previous runtime and inspect an interrupted switch |
| [Test results](RESULTS.md) | Hardware, measured performance and outstanding checks |
| [Upstream patches](PATCHES.md) | Why each change exists and when it can be removed |

---

## Example Compose configuration

The included [compose.yaml](compose.yaml) runs a Fedora 45 container with standard Mesa packages. Here's the same setup with the smoke image selected explicitly.

```yaml
services:
  graphics:
    image: flint-smoke:45
    devices:
      - "lighter.sh/gpu=all"
    environment:
      DISPLAY: ${X11_DISPLAY:?start with flint}
      XAUTHORITY: /run/xquartz.auth
      VK_DRIVER_FILES: /usr/share/vulkan/icd.d/virtio_icd.aarch64.json
      MESA_LOADER_DRIVER_OVERRIDE: zink
      LIBGL_KOPPER_DRI2: "true"
      MESA_VK_WSI_DEBUG: sw,noshm
    volumes:
      - "${X11_AUTH_FILE:?start with flint}:/run/xquartz.auth:ro"
    command: glxgears
```

`flint start` starts the authenticated relay, sets the display and authority variables for the child process, and closes the relay when the command exits.

```bash
# Run a Vulkan cube using the same service
flint start docker --context lighter compose run --rm graphics vkcube --c 120

# Try host-side MIT-SHM presentation
FLINT_DISPLAY=x11-mitshm flint start docker --context lighter compose run --rm graphics
```

## Testing CAN without hardware

Run a loopback test in an isolated network namespace. The test creates `vcan0`, sends Classic CAN and CAN FD frames, checks the received bytes and removes the interface.

```bash
docker --context lighter run --rm --network none --cap-add NET_ADMIN \
  -i flint-smoke:45 sh -s < tests/can.sh
```

---

## Platform support

| Platform or feature | Status |
|---|---|
| Apple Silicon, macOS 26+ | Tested on an M4 MacBook Air with macOS 26.7.3 |
| Fedora 45 ARM64 | Reference image with distribution Mesa |
| Ubuntu 24.04 and 26.04 ARM64 | Optional compatibility package for graphics |
| XQuartz | Standard X11 by default, experimental host-side MIT-SHM |
| Virtual CAN | Classic CAN and CAN FD loopback tested in Lighter. VXCAN tested in QEMU |
| Physical USB CAN adapters | Drivers built in. Hardware and hotplug unverified |

## Contributing

Small, independently testable changes are welcome. For graphics issues, include your Mac model, macOS and XQuartz versions, container image, display mode and the renderer reported by `flint probe`. For CAN issues, include the interface type and which network namespace owns it.

Flint builds on the work of Fieldwork, Mesa, LunarG/KosmicKrisp, virglrenderer, Steamac and XQuartz. See the [patch inventory](PATCHES.md) for individual contributions.

## License

Flint's original code is available under the [MIT License](LICENSE). Third-party code and derived patches retain their respective licenses.
