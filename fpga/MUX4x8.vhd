library ieee;
use ieee.std_logic_1164.all;


entity MUX4x8 is

port(
	A,B,C,D : in std_logic_vector( 7 downto 0);
	sel	  : in std_logic_vector(1 downto 0);
	data: out std_logic_vector( 7 downto 0)
);

end entity;

architecture beh of MUX4x8 is
begin

    with sel select
        data <= A                when "00",
                B                when "01",
                C                when "10",
                D                when "11",
                (others => '1')  when others;

end architecture;

