# Local qualification, 27 December 2026

Apple M4, 24 GiB, macOS 26.7.3, SDK 26.5, XQuartz 2.8.7. The release host and the earlier working experiment are separate measurements.

## Candidate

| Status | Check | Evidence |
|---|---|---|
| Passed | Pinned sources and patch application | Clean Lighter patch check, Mesa archive comparison, virgl diff, 57 strict Linux patches, official rootfs SHA-256 identical to reference |
| Passed | ARM64 release, ad hoc signature and static probe | lighter 0.13.11, UUID B6EB084A-4443-3C15-B7F0-2BA9A7DCCF1E, Apple M4 Vulkan 1.4, static KosmicKrisp interface 7. Symbol and dylib inspection passed |
| Passed | Isolated real Lighter boot, stop and restart | Bundle UUID matches CLI. 2 vCPUs, 2 and 3 GiB smoke homes. Linux 6.18.52-lighter, Docker 28.3.3, ARM64. Default route, host.docker.internal and volume persistence checked |
| Passed | Kernel and virtual CAN | All 13 requested built-ins, netlink, bit timing, modules off, USB/IP VHCI, ACM and USB serial verified. In an isolated Docker namespace on Lighter, received 123#11223344 and a 12-byte FD frame on 456. Independent QEMU boot also passed VCAN and VXCAN 321#A1B2 across namespaces |
| Failed | Initial automation session only, guest Vulkan device creation, EGL and GLX with either relay | MTLCompilerService lookup error 141 in the launching session, then VK_ERROR_INVALID_SHADER_NV. Standalone Metal source compilation and launchctl GUI lookup failed independently. No CPU fallback accepted. The installer must stop before replacement in this condition |
| Passed | Installer inspection and local tests | Read-only plan found the stock 0.13.11 runtime, format 1, 30 containers, 181 image IDs, 27 volumes, five networks. Three simulated rollback tests and four proxy tests passed |
| Passed | Logged-in Terminal retry, 16:46 | Two boots, static KosmicKrisp interface 7, no Metal compiler error, clean shutdown and temporary home removed. Nine Docker bridge activations match the complete smoke sequence through the second vkcube invocation. The fail-fast script reached that stage after EGL, stock X11 and both GLX checks. The machine log omits final exit status and SHM counters, so the final cube result and translation count remain unverified. |
| Untested | Candidate application and deployment gates | Blender, RViz, RGB-D, fresh installation, live swap, launch agent, upgrade and live rollback, reboot, sleep, endurance, interaction, second Mac and native Linux |
| Untested | Physical interfaces | USB CAN/FD, hotplug, bitrates, ISO-TP, J1939, BCM, gateway, serial and other USB devices. No hardware attached |

Build evidence for this machine only, not universal expected hashes.

- CLI SHA-256 `f59f4e6b94d1c546daf199deda44fd1d7fbbd68d2318ca6c3598c0b44531774e`
- Kernel SHA-256 `fa8979e97ac71f74ead48f7aee21bd81d0ae7e999c872a42e309d8b330f6de7e`

**Untested clean bootstrap.** Host DNS failed for GitHub. Development used verified local sources, offline Cargo dependencies matching the lockfile, a local ARM64 Ubuntu 24.04 kernel builder with upstream dependencies, and a cached Fedora 45 test image extended with iproute and can-utils. The packaged Debian builder, clean network fetches, fresh Fedora Dockerfile and Ubuntu image rebuilds still need an end-to-end run. Tests used local staged artifacts. There is no published repository or image.

To retry a normal stage in a logged-in Terminal, set B to the absolute build directory containing release and smoke.tar, then run `tests/qualify "$B"`. This creates a disposable home and never registers a login agent. See its adjacent qualification log. If Metal compilation still fails check the active login and Metal services before investigating driver errors.

## Existing experimental VM, control only

**Passed** on the private g43 debug host, UUID 8FC4DA8A-6E52-3B66-B8BF-4B0096A9E033, 8 vCPUs, 12 GiB. Static KosmicKrisp confirmed. The packaged relay with a local socket override passed Fedora 45 Mesa 26.3.2 GLX 4.6, invalid-cookie rejection and stock vkcube on both paths. The accelerated run translated 30 of 30 cube image requests, none pending. The EGL compute and geometry test and both 1280×800 Compose triangles passed on the control. Zink warns about missing EXT_custom_border_color. No OpenGL conformance claim.

**Passed** on the existing Ubuntu compatibility workload with stock X11. RViz reported OpenGL 4.6 and MuJoCo identified Zink/Venus Apple M4. 900 pairs at 29.9997 Hz, zero relative error at 0.5 m and 1.5 m, zero invalid pixels. Frame spacing p95 was 56 ms, with 80 intervals above 50 ms. Average rate does not establish smooth delivery.

**Failed** error-free X11 operation. Stock tracing reproduced BadAccess on SysV ShmAttach (10/133/1), BadAtom on GetSelectionOwner (5/23/0), and BadWindow on Present minor 3 (3/146/3) during shutdown. Stock teardown also produced BadDrawable for GetGeometry and PutImage. The same Present error appeared with the proxy. The three original errors do not identify failures of private AttachFd or ShmPutImage. Their underlying causes remain open.

Earlier short reference runs, completed application loops per second, rounded. These are neither displayed FPS nor physical latency.

| Workload | Stock X11 | Host MIT-SHM |
|---|---:|---:|
| GL 1280×800 | 118 | 265 |
| Vulkan 1280×800 | 131 | 499 |
| GL 1920×1080 | 76 | 123 |
| Vulkan 1920×1080 | 79 | 180 |
| Blender 1280×800 draw callbacks/s | 45.90 | 45.76 |

Keep stock as default while qualifying the proxy. No inference about RAM scaling. Raw measurements, identity logs, machine logs and private benchmark captures stay in the original experiment outside this source tree.
