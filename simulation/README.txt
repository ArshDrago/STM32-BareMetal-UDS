Quick note: Run on Linux with vcan0

Setup vcan0:

sudo modprobe vcan
sudo ip link add dev vcan0 type vcan
sudo ip link set up vcan0

Compile and run receiver.c:

gcc -o receiver receiver.c
./receiver

Run sender.py:

python3 sender.py
