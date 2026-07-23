library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;
library work;
use work.utils_pkg.all;

entity up_counter is

generic ( COUNT_UNTIL : natural := 20 );

port(
	clk,clear : in std_logic;
	inc : in std_logic;
	EQ: out std_logic
);

end entity;


architecture beh of up_counter is 

 constant COUNT_WIDTH : natural := clog2(COUNT_UNTIL + 1);

    signal cnt, cntnext : unsigned(COUNT_WIDTH - 1 downto 0);
 
begin

process(clk) begin
 
		if rising_edge(clk) then
		  if ( clear = '1') then 
		    cnt <= ( others => '0');
		  else
			cnt <= cntnext;
		  end if;
        end if;

end process;



 
process(cnt, inc) begin

		cntnext <= cnt;
		
		 if ( inc = '1') then 
		 
		 if ( cnt = to_unsigned(COUNT_UNTIL - 1, cnt'length) ) then
          cntnext <= (others => '0');
		   
       else
          cntnext <= cnt + 1; 
		 
		 end if;
		 
		end if;

end process;

EQ <= '1' when cnt = to_unsigned(COUNT_UNTIL - 1, cnt'length) else '0';

end beh;

