# FPGA — UART command transmitter (VHDL)

The user-interface side of the project: four push-buttons on a Cyclone IV FPGA, each mapped to a command that is serialised as a single **UART frame** and sent to the STM32 over one wire. Designed at RTL as a classic **control path + datapath**, and verified in ModelSim and on a scope.

<p align="center">
  <img src="../docs/images/fpga_cp_dp.png" alt="Top-level CP/DP" height="200">
  <img src="../docs/images/fpga_fsm.png" alt="Control-path FSM" height="200">
</p>

## Module hierarchy

| File | Role |
|------|------|
| `myuart.vhd` | **Top level** — connects CP + DP; ports: `key1..4`, `rst`, `clk`, `tx` |
| `CP.vhd` | **Control path** — 4-state Moore FSM that sequences one frame |
| `DP.vhd` | **Datapath** — instantiates everything below |
| `debouncing.vhd` | Button debouncer (one per key) |
| `key_detector.vhd` | Turns a press into a single-clock event (`key_detect`) |
| `encoder_priority.vhd` | Priority encoder → selects one of A/B/C/D |
| `MUX4x8.vhd` | 4→1 mux of the four 8-bit ASCII command bytes |
| `protocol.vhd` | Assembles the 11-bit frame (start + data + parity + stop) |
| `shift_register11b.vhd` | 11-bit shift register, LSB-first, idles high |
| `up_counter.vhd` | Generic counter (used for the baud tick and the bit index) |
| `utils_pkg.vhd` | Shared types/constants |
| `myuart_tb.vhd` | Testbench |

## Control-path FSM

| State | Action |
|-------|--------|
| `IDLE` | counters cleared; wait for `key_detect` |
| `LOAD` | load the frame into the shift register, enable TX, start the bit index |
| `COUNTING` | run the baud counter for one bit period (`cnt_EQ`) |
| `SHIFTING` | shift out the next bit, advance the index; return to `COUNTING`, or to `IDLE` after the 11th bit (`index_EQ`) |

## Frame format

Transmitted **start bit first, data LSB-first**:

```
start(0) | d0 d1 d2 d3 d4 d5 d6 d7 | parity(even) | stop(1)     = 11 bits  (8E1)
```

- **Command bytes:** `A=0x41`, `B=0x42`, `C=0x43`, `D=0x44`.
- **Key → command:** KEY1→A, KEY2→B, KEY3→C, KEY4→D.
- **Priority** (simultaneous presses): KEY3 > KEY2 > KEY4 > KEY1.
- Even parity (`parity_odd` generic = `'0'`); the line idles high.

These map to the STM32 states: A→IDLE, B→ON, C→OFF, D→READOUT.

## Timing

With a 50 MHz clock and 115200 baud, the baud counter divides by

```
CLKS_PER_BIT = 50 000 000 / 115 200 = 434   →   115 207 baud  (+0.006 %)
```

well within a UART receiver's tolerance. The frame-index counter counts the 11 bits.

## Pin assignment (RZ301 board, Cyclone IV `EP4CE6E22C8`)

| Signal | Pin | Note |
|--------|-----|------|
| `clk` | PIN_23 | 50 MHz on-board oscillator |
| `key1`..`key4` | PIN_88 – PIN_91 | user push-buttons |
| `rst` | PIN_25 | active-high reset |
| `tx` | PIN_142 | UART TX to the STM32 (free header GPIO) |

## Simulate / synthesize

- **Simulate:** run `myuart_tb.vhd` in ModelSim (top = `myuart_tb`) — the waveform shows a full 11-bit frame per key press.
- **Synthesize:** compile in Quartus for device `EP4CE6E22C8`, apply the pin assignment above, and program the board.
