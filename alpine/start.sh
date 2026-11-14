#!/bin/sh
# Started by getty on tty1 instead of the login prompt (see /etc/inittab),
# so the game appears as soon as the VM boots, with no username or password.
# When a game ends, this script exits and init starts it again for a new game.
cd /root/DotsAndBoxes || exit 1
clear
./dotsandboxes
echo
echo "Press Enter to start a new game."
read -r _
