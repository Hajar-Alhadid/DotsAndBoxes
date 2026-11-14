# Running the game on Alpine Linux

The game runs in a VirtualBox VM with Alpine Linux 3.24 (the "virt" edition), which has no
graphical interface. When the VM boots, the game appears on the first console right away,
without asking for a username or password.

## How the game starts automatically

In `/etc/inittab`, the line for the first console (tty1) normally starts a login prompt:

```
tty1::respawn:/sbin/getty 38400 tty1
```

It is replaced with:

```
tty1::respawn:/sbin/getty -n -l /root/start.sh 38400 tty1
```

- `-n`: getty does not ask for a username.
- `-l /root/start.sh`: getty runs `start.sh` instead of the login program, and `start.sh` runs the game.
- `respawn`: when `start.sh` ends, init starts it again, so a finished game is followed by a new one.

Consoles 2 to 6 (Alt+F2 to Alt+F6) keep the normal root login for maintenance.

## Setup steps

1. Install Alpine to the virtual disk with `setup-alpine` (disk mode `sys`).
2. Install the tools: `apk add build-base gdb git` (and `valgrind` for memory checks).
3. Copy the project to `/root/DotsAndBoxes` and run `make`.
4. Copy `alpine/start.sh` to `/root/start.sh` and run `chmod +x /root/start.sh`.
5. Change the tty1 line in `/etc/inittab` as shown above (a backup is kept as `/etc/inittab.bak`).
6. Reboot. The game appears on the first console.
