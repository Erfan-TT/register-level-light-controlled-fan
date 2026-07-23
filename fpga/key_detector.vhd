library ieee;
use ieee.std_logic_1164.all;


entity key_detector is

port(
	clk : in std_logic;
	RK1, RK2, RK3, RK4 : in std_logic;
	key_detect: out std_logic
);

end entity;


architecture beh of key_detector is 

  signal key_any : std_logic;                     -- combinational OR of inverted keys
  signal key_af  : std_logic := '1';              -- registered (anti-glitch)
  signal key_pr  : std_logic := '1';              -- previous registered value
  signal key_detect_temp : std_logic := '0' ; 
 
begin

  -- Combinational: any key pressed (active-low keys)
  key_any <= (not Rk1) or (not Rk2) or (not Rk3) or (not Rk4);

process(clk)
  begin
    if rising_edge(clk) then
        key_af <= key_any;    -- register to filter glitches
        key_pr <= key_af;     -- previous value for edge detection
        if( key_pr = '0' and key_af = '1') then -- rising edge on registered signal
        key_detect_temp <= '1';
        else key_detect_temp <= '0';
        end if;
    end if;
end process;

key_detect <= key_detect_temp;

end beh;

