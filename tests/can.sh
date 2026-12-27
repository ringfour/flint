#!/bin/sh
# Use only in a disposable network namespace.
set -eu
cleanup(){
 if [ -n "${receiver:-}" ];then kill "$receiver" 2>/dev/null || true;fi
 ip link del vcan0 2>/dev/null || true
 rm -f /tmp/flint-can-rx
}
ip link add dev vcan0 type vcan
trap cleanup EXIT
ip link set vcan0 mtu 72 up
candump -T 5000 -n 2 -L vcan0 >/tmp/flint-can-rx &
receiver=$!
sleep 1
cansend vcan0 123#11223344
cansend vcan0 456##1112233445566778899AABBCC
wait "$receiver"
receiver=
cat /tmp/flint-can-rx
grep -qi '123#11223344' /tmp/flint-can-rx
grep -qi '456##.112233445566778899AABBCC' /tmp/flint-can-rx
echo 'PASS VCAN classic and FD loopback'
