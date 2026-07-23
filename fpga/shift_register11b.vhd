library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;


entity shift_register11b is
port(
	clk,rst : in std_logic;
	ld, sh : in std_logic;
	Din : in std_logic_vector(10 downto 0);
	Dout: out std_logic
);

end entity;


architecture beh of shift_register11b is 

signal reg, regnext : std_logic_vector( 10 downto 0);
 
begin

process(clk, rst) begin
 
		if ( rst = '1') then 
		  reg <= ( others => '1'); -- reset should make the tx line equal to one.
		  
       elsif rising_edge(clk) then
			reg <= regnext;
        end if;

end process;



 
process(reg, ld, sh) begin

	regnext <= reg;
	
	if ld = '1' then
		regnext <= Din;
	elsif sh = '1' then
		regnext <= '1' & reg(10 downto 1);
	end if;	
	
end process;

Dout <= reg(0);

end beh;

