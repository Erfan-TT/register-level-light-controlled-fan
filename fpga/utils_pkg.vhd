library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

package utils_pkg is

    function clog2(n : positive) return natural;

end package utils_pkg;


package body utils_pkg is

    function clog2(n : positive) return natural is
        variable result : natural := 0;
        variable value  : natural := n - 1;
    begin
        while value > 0 loop
            result := result + 1;
            value := value / 2;
        end loop;
        return result;
    end function;

end package body utils_pkg;