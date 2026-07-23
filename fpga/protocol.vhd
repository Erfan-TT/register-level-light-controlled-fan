library ieee;
use ieee.std_logic_1164.all;

entity protocol is
    generic (
        parity_odd : std_logic := '0'
    );

    port(
        data  : in  std_logic_vector(7 downto 0);
        frame : out std_logic_vector(10 downto 0)
    );
end entity;

architecture beh of protocol is

    constant STARTBIT : std_logic := '0';
    constant STOPBIT  : std_logic := '1';

begin

    process(data)
        variable parity : std_logic;
    begin
        parity := parity_odd;

        for i in data'range loop
            parity := parity xor data(i);
        end loop;

        frame(0) <= STARTBIT;
        frame(8 downto 1) <= data;
        frame(9) <= parity;
        frame(10) <= STOPBIT;
    end process;

end architecture;