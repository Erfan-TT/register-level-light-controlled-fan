library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use ieee.numeric_std.all;

entity myuart is
  generic (
    CLOCK_FREQ : integer := 50_000_000;
    BAUD_RATE  : integer := 115_200
  );
  port(
    key1, key2, key3, key4 : in  std_logic;
    rst, clk               : in  std_logic;   -- rst is active-high in THIS file
    tx                     : out std_logic
  );
end entity;

architecture structural of myuart is

	signal ld, sh, En_tx, CNT_EQ, Key_detect, INDEX_EQ, CNT_cl, CNT_inc, index_cl, index_inc: std_logic;
  
 component CP is
				
port(
				rst, clk               : 						in  std_logic;   -- rst is active-high in THIS file
				key_detect, index_EQ, cnt_EQ :				in  std_logic;
				CNT_cl, CNT_inc, index_cl, index_inc : 	out  std_logic;
				LD, SH, En_tx : 									out  std_logic
  );
  
 end component; 
 
 

component DP is
	generic ( parity_odd : std_logic := '0'; 
				CLOCK_FREQ : integer := 50_000_000;
				BAUD_RATE  : integer := 115_200);
				
port(
				key1, key2, key3, key4 :				   	in  std_logic;
				rst, clk               : 						in  std_logic;   -- rst is active-high in THIS file
				CNT_cl, CNT_inc, index_cl, index_inc : 	in  std_logic;
				LD, SH, En_tx : 									in  std_logic;
				key_detect, index_EQ, cnt_EQ :		   	out std_logic;
				tx :						                     out std_logic
  );
  
 end component; 

begin

 -- DP
 U_DP: DP generic map( parity_odd => '0', CLOCK_FREQ => CLOCK_FREQ , BAUD_RATE => BAUD_RATE)
 port map( key1 => key1 ,key2 => key2, key3 => key3,
 key4 => key4 , rst => rst, clk => clk, CNT_cl=> CNT_cl, CNT_inc => CNT_inc, index_cl=> index_cl,index_inc=> index_inc, LD => LD, SH => SH,
 En_tx => En_tx, key_detect=> key_detect,index_EQ => index_EQ, cnt_EQ =>cnt_EQ , tx => tx);

 -- CP
 U_CP: CP
 port map(rst => rst, clk => clk, CNT_cl=> CNT_cl, CNT_inc => CNT_inc, index_cl=> index_cl,index_inc=> index_inc, LD => LD, SH => SH,
 En_tx => En_tx, key_detect=> key_detect,index_EQ => index_EQ, cnt_EQ =>cnt_EQ);
  
end structural;




