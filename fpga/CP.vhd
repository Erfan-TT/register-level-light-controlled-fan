library IEEE;
use IEEE.std_logic_1164.all;
use IEEE.numeric_std.all;


entity CP is
				
port(
				rst, clk               : 						in  std_logic;   -- rst is active-high in THIS file
				key_detect, index_EQ, cnt_EQ :				in  std_logic;
				CNT_cl, CNT_inc, index_cl, index_inc : 	out  std_logic;
				LD, SH, En_tx : 									out  std_logic
  );
  
 end entity; 
 
 
 architecture beh of CP is 
 
  type statetype is (IDLE, LOAD, COUNTING, SHIFTING);
  signal state, statenext : statetype;
  
  begin
  
  --Combinational process:
  
  combprocess: process(state, key_detect, index_EQ, cnt_EQ) begin
  
  -- defaults
	statenext <= state;
	CNT_cl <= '0';
	index_cl <= '0';
	CNT_inc <= '0';
	index_inc <= '0';
	ld <= '0';
	sh <='0';
	En_tx <= '0';
	
	case state is 
	
	when IDLE => 
	CNT_cl <= '1';
	index_cl <= '1';
	
	if key_detect = '1' then
	statenext <= LOAD;
	
	else statenext <= IDLE;
	end if;
	
	
	when LOAD => 
	ld <= '1';
	En_tx <= '1';
	index_inc <= '1';
	
	statenext <= COUNTING;
	
	
	when COUNTING => 
	En_tx <= '1';
	CNT_INC <= '1';
	if( CNT_EQ = '1') then
	statenext <= shifting;
	else statenext <= COUNTING;
	end if;
	
	
	when SHIFTING => 
	
	sh <= '1';
	index_INC <= '1';
	En_Tx <= '1';
	
	if( index_EQ ='1') then 
	statenext <= IDLE;
	else statenext <= COUNTING;
	end if;
	
end case;

end process;


-- sequencial process :

process (clk, rst) begin

if( rst = '1') then

	state <= IDLE;
	
	elsif ( rising_edge(clk)) then 
	state <= statenext;
	
	end if;
	
end process;

end beh;
	