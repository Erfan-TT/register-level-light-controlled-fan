library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity debouncing is
  port(
    keyout      : out std_logic;
    clk, rst    : in  std_logic;  -- rst is active-high (consistent with top-level)
    keyin       : in  std_logic
  );
end entity;

architecture beh of debouncing is

  constant CLK_HZ      : integer := 50_000_000;
  constant DEBOUNCE_MS : integer := 10;
  constant count_max   : integer := (CLK_HZ/1000) * DEBOUNCE_MS; -- 500_000

  signal cnt : integer range 0 to count_max := 0;

  signal current_stable_val : std_logic := '1';
  signal s0, s1             : std_logic := '1'; -- synchronizer

begin

  keyout <= current_stable_val;

  process(clk)
  begin
    if rising_edge(clk) then
      if rst = '1' then
        cnt <= 0;
        current_stable_val <= '1';
        s0 <= '1';
        s1 <= '1';
      else
        -- 2FF synchronizer
        s0 <= keyin;
        s1 <= s0;

        -- debounce
        if current_stable_val = s1 then
          cnt <= 0;
        elsif cnt < count_max then
          cnt <= cnt + 1;
        else
          cnt <= 0;
          current_stable_val <= s1;
        end if;

      end if;
    end if;
  end process;

end architecture;