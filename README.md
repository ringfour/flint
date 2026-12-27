# Flint

Local release candidate for Apple Silicon. Flint builds [Lighter](https://github.com/fieldwork-ai/lighter/tree/5387bb9b63bf97ab1b5a93863a1678759a673c03) with SocketCAN and accelerated Linux graphics. It keeps Lighter's VM, Docker daemon, CLI, guest init and GPU CDI registration. **Live replacement is unqualified.** Read [qualification results](RESULTS.md) before installing.

Mesa Zink → Venus → virtio-gpu → virglrenderer → statically linked LunarG/Mesa KosmicKrisp → Metal. XQuartz owns individual windows and input. Headless workloads need no relay. There is no automatic injection of graphics libraries.

## Build and install

Use an unprivileged graphical login on macOS 26+ with the following prerequisites.

- Install Apple's Command Line Tools with `xcode-select --install` or select Xcode. Use a macOS 26 SDK with Clang, Apple ld/libtool, nmedit, codesign and working Metal services. The tested SDK was 26.5. Install [XQuartz](https://www.xquartz.org/) and log in again. Keep X11 TCP listening disabled.
- Use Git, curl, tar, shasum, Python 3.10+ with venv and pip, Rust/Cargo 1.101.0 for aarch64-apple-darwin, pkg-config, LLVM/Clang 23.1.7 with shared libraries, SPIRV-LLVM-Translator 23.1.4 and SPIRV-Tools 1.4.363.0. Put llvm-config on PATH and the two pkgconfig directories on PKG_CONFIG_PATH. With rustup use `rustup toolchain install 1.101.0`. The installer creates a venv for the pinned Meson, Ninja and generator packages. No Homebrew requirement.
- Provide the Docker CLI and a running **local Linux ARM64 Docker engine** with host directory sharing for the checkout and cache, plus Compose v2 for examples. Existing stock Lighter or a temporary Docker Desktop builder can bootstrap the kernel. A bare Mac without a builder cannot build the guest. The script does not install a builder or create a permanent bootstrap VM. Allow at least 20 GiB host build space, extra space for artifacts and backups, and ample builder storage for a kernel build. Ensure outbound access to upstream Git, archive and package servers.
- Add `export PATH="$HOME/.local/bin:$PATH"` to your shell startup file before the old Lighter path. Use a home path without spaces. Unset LIGHTER_HOME, LIGHTER_GUEST_DIR, DOCKER_HOST and DOCKER_CONTEXT. Select the builder via Docker context. Keep the default Lighter home at ~/.lighter.

From this local checkout run

```sh
./install.sh --plan         # read-only inventory
./install.sh                # build, qualify, review and approve the switch
```

For compilation only use `./install.sh --build-only`. The script prints the build directory under ~/Library/Caches/flint and keeps build.log. The build runs scripts/preflight, sources, host, guest and stage in order. [versions.env](versions.env) pins the Lighter, virglrenderer and Venus commits and SHA-256 values for the official Lighter, Mesa and kernel archives. The only reused guest payload is the matching official 0.13.11 rootfs. The kernel builds from Linux 6.18.52 with Lighter's patches. Cargo uses Cargo.lock. Source pins do not freeze distribution package repositories or guarantee bit-identical compiler output. See [patch inventory](PATCHES.md).

Normal installation also builds a local Fedora smoke image, starts and stops a disposable qualification home, and runs tests before asking for approval. Builds populate the selected builder cache and local image tags. The existing VM keeps running until you type `install`. Stop applications first. Containers will be interrupted and restart according to their Docker policies. Keep a separate offline backup of important state. The installer saves binaries, guest assets and configuration, **not a copy of the data disk**.

Existing installations must match version 0.13.11, format 1 and the pinned rootfs. Unsupported layouts, alternate services, configured USB attachments, LAN or direct mode require review. Local ad hoc signing carries the Hypervisor entitlement. Fieldwork's restricted VM networking entitlement is unavailable. Use standard NAT. Bridging, direct networking, privileged port helpers and optional accelerators are unqualified. No system protections are changed.

Fresh installs ask for CPU, memory and disk. Defaults on a 24 GiB M4 Air are 8 CPUs, 12 GiB and 64 GiB. Existing resource settings are retained and GPU enabled. No disk resizing. Versioned pairs live under ~/.local/share/flint. The installer switches user links for lighter and flint, uses `lighter install` for dev.lighter.machine, checks the generated bundle UUID and guest path, and restores the selected Docker context. Homebrew files stay in place. Use `hash -r` or open a fresh shell. Avoid invoking another Lighter by absolute path or running separate startup services against this home.

```sh
command -v lighter
lighter status
lighter config
docker --context lighter info
tests/smoke
```

## Windows

Stock X11 is the default. Start applications as foreground children so the session ends with the application. The relay uses a per-session random cookie on loopback and authenticates separately over the XQuartz launchd socket. Anyone with the mounted cookie has X11 client access. Only use trusted containers. No xhost changes.

```sh
flint probe
FLINT_DISPLAY=x11-mitshm flint probe
flint start docker --context lighter compose run --rm graphics
FLINT_DISPLAY=x11-mitshm flint start docker --context lighter compose run --rm graphics vkcube --c 120
flint start sh -c 'docker --context lighter run --rm --device lighter.sh/gpu=all \
  -e DISPLAY="$X11_DISPLAY" -e XAUTHORITY=/run/xquartz.auth \
  --mount "type=bind,src=$X11_AUTH_FILE,dst=/run/xquartz.auth,readonly" \
  -e VK_DRIVER_FILES=/usr/share/vulkan/icd.d/virtio_icd.aarch64.json \
  -e MESA_LOADER_DRIVER_OVERRIDE=zink -e LIBGL_KOPPER_DRI2=true \
  -e MESA_VK_WSI_DEBUG=sw,noshm flint-smoke:45 glxinfo -B'
flint stop
```

[compose.yaml](compose.yaml) uses the Fedora 45 test image with distribution graphics packages. Set QT_QPA_PLATFORM=xcb for Qt if needed. Leave guest WSI on sw,noshm. Pixels still cross the VM socket. The experimental proxy translates eligible little-endian 24-depth, 32-bpp ZPixmap requests to local MIT-SHM 1.2 AttachFd and ShmPutImage. It reserves a private XID, translates sequence numbers and consumes completion events before slot reuse. Up to four connections use two 8 MiB slots each. Other paths use normal X11. A completion records server consumption only. Check for nonzero 'shm' counts. Use FLINT_DISPLAY=x11-stock for fallback. FLINT_TRACE_ERRORS=1 traces stock protocol error numbers. Run `flint stop` after an interrupted session. If Xauthority fails, verify XQuartz and xdpyinfo in the same login.

For loop timing change gl to vk for Vulkan and 0 to 1 for interval one or -1 for offscreen.

```sh
FLINT_DISPLAY=x11-mitshm flint start docker --context lighter compose run --rm \
  -v "$PWD/tests:/tests:ro" graphics /tests/triangle gl 1280 800 0
```

## Optional Ubuntu package

`./images/build` uses the selected local Docker builder. It produces flint:24.04 and flint:26.04 from pinned Ubuntu images, plus flint-package containing /flint-mesa.deb. The stock Mesa package pins are 25.2.8-0ubuntu0.24.04.5 and 26.2.4-1ubuntu1~26.04.1 respectively. If repositories retire those versions, use matching archives and requalify. The compatibility build installs flint-mesa 26.3.3-3 under /opt/flint with one guest patch. To extract for ordinary APT use

```sh
id=$(docker create flint-package /unused)
docker cp "$id:/flint-mesa.deb" .
docker rm "$id"
# Inside the target ARM64 Ubuntu image with the file copied in
apt-get update && apt-get install -y ./flint-mesa.deb
```

Select the compatibility libraries only for accelerated containers. Replace the Fedora ICD path and add these environment values in Compose.

```yaml
VK_DRIVER_FILES: /opt/flint/share/vulkan/icd.d/virtio_icd.aarch64.json
__GLX_VENDOR_LIBRARY_NAME: flint
__EGL_VENDOR_LIBRARY_FILENAMES: /opt/flint/share/glvnd/egl_vendor.d/50_mesa.json
```

Keep distro defaults on native Linux. Other images are best effort. No registry is required for local outputs.

## SocketCAN

CAN devices are Linux network interfaces. The following test adds vcan0 inside an isolated container, checks Classic and FD loopback and deletes the link.

```sh
docker --context lighter run --rm --network none --cap-add NET_ADMIN -i flint-smoke:45 sh -s < tests/can.sh
```

For VXCAN run the independent kernel test after a build, with B set to its printed directory.

```sh
docker build -t flint-can-lab -f tests/Qemu tests
docker run --rm -v "$PWD/tests:/tests:ro" -v "$B/out:/out:ro" flint-can-lab /tests/qemu.sh
```

VXCAN links namespaces explicitly. It does not bridge a physical bus. Use `lighter usb list` and review `lighter usb attach --help` for manual bench testing. Verify USB/IP enumeration and the network namespace before configuring bitrate. Only grant NET_ADMIN to setup processes. No /dev/can0 mapping, automatic attachment, host-network assumption or live-bus transmission. GS_USB, PEAK, Kvaser and SLCAN hardware remain experimental.

## Recovery

To update, pull a qualified revision and run ./install.sh again. No background updater. To restore one previous installation run `flint stop` then `./uninstall.sh` and review the prompt. It removes the active registration and links, restores saved configuration and previous links, and restarts the previous runtime if previously active. Without a predecessor the home, disk and Docker context remain. Backups and build logs are retained. Remove only reviewed inactive build directories after checking active.json and its rollback chain.

If smoke fails, the installer attempts a graceful stop and same-format restoration. If pending.json remains under ~/.local/share/flint, keep the VM stopped. Inspect its folder, previous/bin, previous/share/lighter, saved config.json, live disk identity and original executable before recovery. If a Homebrew update removed the original keg, restore the exact matched pair first. Do not copy an old config over an upgraded disk, start two VMs, or delete ~/.lighter. Escalate a format mismatch to the Lighter migration procedure.

Thanks to Fieldwork/Lighter, Mesa, LunarG/KosmicKrisp, virglrenderer, Steamac and XQuartz. The intent is to retire downstream changes as upstream equivalents become available.
