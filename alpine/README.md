# Running the game on Alpine Linux

We run the game in a VirtualBox VM with Alpine Linux 3.24 (the "virt" edition). It has no
graphical interface, and the game shows up on the first console as soon as the VM boots,
without asking for a username or password.

## How the auto-start works

On Alpine, `/etc/inittab` decides what runs on each console. For the first console (tty1)
the default line starts a normal login prompt:

```
tty1::respawn:/sbin/getty 38400 tty1
```

We changed it to:

```
tty1::respawn:/sbin/getty -n -l /root/start.sh 38400 tty1
```

- `-n` tells getty not to ask for a username.
- `-l /root/start.sh` makes getty run our `start.sh` instead of the login program, and
  `start.sh` runs the game.
- `respawn` means that when `start.sh` exits, init starts it again, so after a game ends you
  get a new one.

Consoles 2 to 6 (Alt+F2 to Alt+F6) still have the normal root login, so you can still get a
shell when you need to fix something.

## Setting it up

1. Install Alpine on the virtual disk with `setup-alpine` (disk mode `sys`).
2. Install the tools: `apk add build-base gdb git` (add `valgrind` if you want memory checks).
3. Copy the project into `/root/DotsAndBoxes` and run `make`.
4. Copy `alpine/start.sh` to `/root/start.sh` and make it executable: `chmod +x /root/start.sh`.
5. Edit the tty1 line in `/etc/inittab` as shown above (keep a backup, we used `/etc/inittab.bak`).
6. Reboot. The game should be the first thing on the screen.

## Updating the game

After changing the code, log in on console 2 (Alt+F2), go to `/root/DotsAndBoxes`, run
`make`, then `reboot` (or just finish the current game, since `start.sh` starts the new
build next time).
