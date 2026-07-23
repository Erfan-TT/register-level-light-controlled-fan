library IEEE;
use IEEE.std_logic_1164.all;
use IEEE.numeric_std.all;


entity DP is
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
  
 end entity; 
 
 
 
 architecture structural of DP is 
 
 
  constant CLKS_PER_BIT : integer := CLOCK_FREQ / BAUD_RATE;
  constant FRAME_BITS : integer := 11; -- start + 8 data + parity + stop
  
  constant A : std_logic_vector(7 downto 0) := "01000001"; -- 'A' 
  constant B : std_logic_vector(7 downto 0) := "01000010"; -- 'B'
  constant C : std_logic_vector(7 downto 0) := "01000011"; -- 'C'
  constant D : std_logic_vector(7 downto 0) := "01000100"; -- 'D'
  
  signal Rk1, Rk2, Rk3, Rk4 : std_logic := '1';
  signal sel : std_logic_vector(1 downto 0); 
  signal data_out : std_logic_vector(7 downto 0);
  signal frame_out : std_logic_vector(10 downto 0);
  signal tx_out : std_logic;
 
 
 component MUX4x8 is

port(
	A,B,C,D : in std_logic_vector( 7 downto 0);
	sel	  : in std_logic_vector(1 downto 0);
	data: out std_logic_vector( 7 downto 0)
);

end component;



component key_detector is

port(
	clk : in std_logic;
	RK1, RK2, RK3, RK4 : in std_logic;
	key_detect: out std_logic
);

end component;



component protocol is
	generic ( parity_odd : std_logic := '0'); -- zero for partity even, one for parity odd 

port(
	data : in std_logic_vector( 7 downto 0);
	frame: out std_logic_vector( 10 downto 0)
);

end component;



component shift_register11b is
port(
	clk,rst : in std_logic;
	ld, sh : in std_logic;
	Din : in std_logic_vector(10 downto 0);
	Dout: out std_logic
);

end component;



component up_counter is

generic ( COUNT_UNTIL : natural := 20 );

port(
	clk,clear : in std_logic;
	inc : in std_logic;
	EQ: out std_logic
);

end component;

   component encoder_priority is
		port(
			KEY1, KEY2, KEY3, KEY4 : in std_logic;
			y: out std_logic_vector( 1 downto 0)
		);
  end component;
  
  

  component debouncing is
    port(
      keyout      : out std_logic;
      clk, rst    : in  std_logic;
      keyin       : in  std_logic
    );
  end component;
 
 
 begin
 
 -- Debouncers no need for the rst 
  U_debounce1: debouncing port map(clk => clk, rst => rst, keyin => key1, keyout => Rk1);
  U_debounce2: debouncing port map(clk => clk, rst => rst, keyin => key2, keyout => Rk2);
  U_debounce3: debouncing port map(clk => clk, rst => rst, keyin => key3, keyout => Rk3);
  U_debounce4: debouncing port map(clk => clk, rst => rst, keyin => key4, keyout => Rk4);

  -- Encoder
  U_encode: encoder_priority
    port map(KEY1 => Rk1, KEY2 => Rk2, KEY3 => Rk3, KEY4 => Rk4,  y => sel); -- real key values

 -- Key Detector
 U_key_detector: key_detector port map( clk => clk, Rk1 => Rk1, Rk2 => Rk2, Rk3 => Rk3, Rk4 => Rk4, key_detect => key_detect );
 
 -- Mux, choosing beetween A, B, C and D
 U_MUX4x8: MUX4x8 port map(A => A, B=>B, C=>C, D=>D, sel => sel, data => data_out);
 
 -- Protocol , generating the frame
 U_protocol: protocol generic map(parity_odd => parity_odd) port map(data => data_out, frame => frame_out);
 
 -- shift_register
 U_shift_register : shift_register11b port map(	clk => clk, rst => rst, ld => ld, sh => sh, Din => frame_out ,Dout => tx_out);

 -- Counter for baud rate
 U_counter_baud_rate : up_counter generic map( COUNT_UNTIL => CLKS_PER_BIT ) port map( clk => clk,clear => CNT_cl, inc => CNT_inc, EQ => CNT_EQ);
 
 -- Counter for index
 U_counter_index : up_counter generic map( COUNT_UNTIL => FRAME_BITS ) port map( clk => clk,clear => index_cl, inc => index_inc, EQ => index_EQ);
 
 -- TX output (idle high)
 tx <= tx_out when En_tx = '1' else '1';
 
 
 end structural;