# Build and install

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

For compilation only use `./install.sh --build-only`. The script prints the build directory under ~/Library/Caches/flint and keeps build.log. The build runs scripts/preflight, sources, host, guest and stage in order. [versions.env](../versions.env) pins the Lighter, virglrenderer and Venus commits and SHA-256 values for the official Lighter, Mesa and kernel archives. The only reused guest payload is the matching official 0.13.11 rootfs. The kernel builds from Linux 6.18.52 with Lighter's patches. Cargo uses Cargo.lock. Source pins do not freeze distribution package repositories or guarantee bit-identical compiler output. See [patch inventory](../PATCHES.md).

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
