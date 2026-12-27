# SocketCAN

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
