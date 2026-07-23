-- =============================================================================
-- Testbench for myuart
-- Tests all 4 keys: KEY1 -> 'A', KEY2 -> 'B', KEY3 -> 'C', KEY4 -> 'D'
-- UART: 115200 baud, 8N1 + even parity (11-bit frame)
-- =============================================================================

library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;

entity myuart_tb is
end entity;

architecture sim of myuart_tb is

  -- Timing constants
  constant CLK_PERIOD   : time    := 20 ns;        -- 50 MHz
  constant CLOCK_FREQ   : integer := 50_000_000;
  constant BAUD_RATE    : integer := 115_200;
  constant CLKS_PER_BIT : integer := CLOCK_FREQ / BAUD_RATE;  -- 434
  -- Each bit takes CLKS_PER_BIT + 1 clocks (COUNTING + SHIFTING/LOAD cycle)
  constant BIT_PERIOD   : time    := CLK_PERIOD * (CLKS_PER_BIT + 1);

  -- DUT signals
  signal clk  : std_logic := '0';
  signal rst  : std_logic := '1';
  signal key1 : std_logic := '1';  -- active-low, default unpressed
  signal key2 : std_logic := '1';
  signal key3 : std_logic := '1';
  signal key4 : std_logic := '1';
  signal tx   : std_logic;

  -- Simulation control
  signal sim_done : boolean := false;

begin

  ---------------------------------------------------------------------------
  -- Clock generator (stops when sim_done is set)
  ---------------------------------------------------------------------------
  clk <= not clk after CLK_PERIOD / 2 when not sim_done else '0';

  ---------------------------------------------------------------------------
  -- DUT instantiation
  ---------------------------------------------------------------------------
  DUT : entity work.myuart
    generic map (
      CLOCK_FREQ => CLOCK_FREQ,
      BAUD_RATE  => BAUD_RATE
    )
    port map (
      key1 => key1,
      key2 => key2,
      key3 => key3,
      key4 => key4,
      rst  => rst,
      clk  => clk,
      tx   => tx
    );

  ---------------------------------------------------------------------------
  -- Stimulus process
  ---------------------------------------------------------------------------
  stim : process

    -- Receives one 11-bit UART frame (start + 8 data + parity + stop)
    -- and returns the data byte, parity bit, and pass/fail status.
    procedure uart_receive (
      signal   tx_line  : in  std_logic;
      variable data_out : out std_logic_vector(7 downto 0);
      variable par_out  : out std_logic;
      variable ok       : out boolean
    ) is
    begin
      -- Wait for falling edge on tx (start bit)
      wait until tx_line = '0';

      -- Advance to middle of start bit
      wait for BIT_PERIOD / 2;
      if tx_line /= '0' then
        report "  ERROR: Start bit not stable at mid-bit" severity error;
        ok := false;
        return;
      end if;

      -- Sample 8 data bits (LSB first)
      for i in 0 to 7 loop
        wait for BIT_PERIOD;
        data_out(i) := tx_line;
      end loop;

      -- Sample parity bit
      wait for BIT_PERIOD;
      par_out := tx_line;

      -- Sample stop bit
      wait for BIT_PERIOD;
      if tx_line /= '1' then
        report "  ERROR: Stop bit not '1'" severity error;
        ok := false;
        return;
      end if;

      ok := true;
    end procedure;

    -- Helper: compute even parity of an 8-bit vector
    function even_parity (d : std_logic_vector(7 downto 0)) return std_logic is
      variable p : std_logic := '0';
    begin
      for i in d'range loop
        p := p xor d(i);
      end loop;
      return p;
    end function;

    -- Local variables
    variable rx_data : std_logic_vector(7 downto 0);
    variable rx_par  : std_logic;
    variable rx_ok   : boolean;
    variable exp_par : std_logic;
    variable pass    : boolean := true;

  begin

    -----------------------------------------------------------------
    -- Reset
    -----------------------------------------------------------------
    report "======================================";
    report "  myuart Testbench Start";
    report "======================================";

    rst <= '1';
    wait for CLK_PERIOD * 20;
    rst <= '0';
    wait for CLK_PERIOD * 20;

    -- Verify TX is idle (high) after reset
    assert tx = '1'
      report "FAIL: TX not idle after reset" severity error;

    -----------------------------------------------------------------
    -- Test 1 : KEY1 => 'A' (0x41 = 0100_0001)
    -----------------------------------------------------------------
    report "TEST 1: KEY1 -> expect 'A' (0x41)";
    key1 <= '0';                       -- press (active-low)

    uart_receive(tx, rx_data, rx_par, rx_ok);
    key1 <= '1';                       -- release

    assert rx_ok
      report "TEST 1 FAIL: frame error" severity error;
    assert rx_data = x"41"
      report "TEST 1 FAIL: data mismatch, got " &
             integer'image(to_integer(unsigned(rx_data)))
      severity error;
    exp_par := even_parity(x"41");
    assert rx_par = exp_par
      report "TEST 1 FAIL: parity mismatch" severity error;

    if rx_ok and rx_data = x"41" and rx_par = exp_par then
      report "TEST 1 PASS";
    else
      pass := false;
    end if;

    wait for BIT_PERIOD * 5;

    -----------------------------------------------------------------
    -- Test 2 : KEY2 => 'B' (0x42 = 0100_0010)
    -----------------------------------------------------------------
    report "TEST 2: KEY2 -> expect 'B' (0x42)";
    key2 <= '0';

    uart_receive(tx, rx_data, rx_par, rx_ok);
    key2 <= '1';

    assert rx_ok
      report "TEST 2 FAIL: frame error" severity error;
    assert rx_data = x"42"
      report "TEST 2 FAIL: data mismatch, got " &
             integer'image(to_integer(unsigned(rx_data)))
      severity error;
    exp_par := even_parity(x"42");
    assert rx_par = exp_par
      report "TEST 2 FAIL: parity mismatch" severity error;

    if rx_ok and rx_data = x"42" and rx_par = exp_par then
      report "TEST 2 PASS";
    else
      pass := false;
    end if;

    wait for BIT_PERIOD * 5;

    -----------------------------------------------------------------
    -- Test 3 : KEY3 => 'C' (0x43 = 0100_0011)
    -----------------------------------------------------------------
    report "TEST 3: KEY3 -> expect 'C' (0x43)";
    key3 <= '0';

    uart_receive(tx, rx_data, rx_par, rx_ok);
    key3 <= '1';

    assert rx_ok
      report "TEST 3 FAIL: frame error" severity error;
    assert rx_data = x"43"
      report "TEST 3 FAIL: data mismatch, got " &
             integer'image(to_integer(unsigned(rx_data)))
      severity error;
    exp_par := even_parity(x"43");
    assert rx_par = exp_par
      report "TEST 3 FAIL: parity mismatch" severity error;

    if rx_ok and rx_data = x"43" and rx_par = exp_par then
      report "TEST 3 PASS";
    else
      pass := false;
    end if;

    wait for BIT_PERIOD * 5;

    -----------------------------------------------------------------
    -- Test 4 : KEY4 => 'D' (0x44 = 0100_0100)
    -----------------------------------------------------------------
    report "TEST 4: KEY4 -> expect 'D' (0x44)";
    key4 <= '0';

    uart_receive(tx, rx_data, rx_par, rx_ok);
    key4 <= '1';

    assert rx_ok
      report "TEST 4 FAIL: frame error" severity error;
    assert rx_data = x"44"
      report "TEST 4 FAIL: data mismatch, got " &
             integer'image(to_integer(unsigned(rx_data)))
      severity error;
    exp_par := even_parity(x"44");
    assert rx_par = exp_par
      report "TEST 4 FAIL: parity mismatch" severity error;

    if rx_ok and rx_data = x"44" and rx_par = exp_par then
      report "TEST 4 PASS";
    else
      pass := false;
    end if;

    wait for BIT_PERIOD * 5;

    -----------------------------------------------------------------
    -- Summary
    -----------------------------------------------------------------
    report "======================================";
    if pass then
      report "  ALL TESTS PASSED";
    else
      report "  SOME TESTS FAILED" severity error;
    end if;
    report "======================================";

    sim_done <= true;
    wait;
  end process;

end architecture;
