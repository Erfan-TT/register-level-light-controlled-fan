library ieee;
use ieee.std_logic_1164.all;


entity encoder_priority is

port(

	KEY1, KEY2, KEY3, KEY4 : in std_logic;
	y: out std_logic_vector( 1 downto 0)
);

end entity;


architecture beh of encoder_priority is 

begin

y <= "10" when KEY3 = '0' else --key3 is off which later becomes 'A'
	  "01" when KEY2 = '0' else --key2 is on which later becomes 'B'
	  "11" when KEY4 = '0' else --key4 is read which later becomes 'A'
	  "00" when KEY1 = '0' else --key1 is auto which later becomes 'A'
	  "00"; -- default is auto KEY1
	  
end beh;

