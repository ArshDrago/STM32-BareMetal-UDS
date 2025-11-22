from machine import Pin
import rp2
import time

# --- Configuration ---
# RX_PIN is GP1, where your voltage divider connects
RX_PIN = 1 

# --- PIO Program ---
# 1. Wait for Start-of-Frame (Logic 0)
# 2. Read 32 bits of data
@rp2.asm_pio(autopush=True, push_thresh=32, in_shiftdir=rp2.PIO.SHIFT_LEFT)
def can_rx_robust():
    wrap_target()
    wait(0, pin, 0)         # Wait for Dominant (0) bit (Start of Frame)
    set(x, 31)              # Prepare to read 32 bits
    label("read_loop")
    in_(pins, 1)            # Sample the bit
    nop() [5]               # Delay to hit middle of next bit (Tuned for 24MHz @ 500kbps)
    jmp(x_dec, "read_loop") # Repeat for 32 bits
    wrap()

# --- Execution ---
# We enable the internal PULL_UP to prevent floating noise triggers
rx_pin_obj = Pin(RX_PIN, Pin.IN, Pin.PULL_UP)

# Run State Machine at 24MHz to match the delay tuning
sm = rp2.StateMachine(0, can_rx_robust, freq=24_000_000, in_base=rx_pin_obj)
sm.active(1)

print(f"--- ROBUST PICO SNIFFER STARTED ---")
print(f"Listening on GP{RX_PIN}...")

while True:
    if sm.rx_fifo() > 0:
        raw = sm.get()
        # Filter out "All 1s" (Idle bus noise)
        if raw != 0xFFFFFFFF: 
            print(f"[CAPTURE] Raw Bits: 0x{raw:08X}")
    time.sleep(0.01)