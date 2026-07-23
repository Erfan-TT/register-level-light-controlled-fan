/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
	
	The STM32 clock is set to 32 MHz
	TIM1 -> the PWM maker, its ARR is set to 99 and its crr is set via the sensor value comming using ADC. the pulse Duty cycle is crr/(arr+1)
	
	TIM2 -> how frequent reading the state , 100 ms period.
	
SPI1_SCK   = PB3 / D13
SPI1_MISO  = PB4 / D12
SPI1_MOSI  = PB5 / D11
SPI_CS     = PA11 / D10

I2C1_SCL   = PB6
I2C1_SDA   = PB7
	
	
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>

#include "ADS1115.h"
#include "flash_log.h"
#include "board_gpio.h"
#include "driver_status.h"
#include "clock_driver.h"
#include "timebase.h"
#include "uart_driver.h"
#include "timers_driver.h"
#include "spi_driver.h"
#include "i2c_driver.h"

/* Private includes ----------------------------------------------------------*/

typedef enum {IDLE = 0, ON = 1, READOUT = 2, OFF = 3} system_state; 

/* ---------------- States ----------------

	IDLE : Reads the ADC, and sets the PWM ( TIM1 ) for motor , LOGGING the ADC values and the state in the memory
	ON : sets the PWM to the default value which turns on the motor , LOGGING the ADC values and the state in the memory
	OFF : sets the PWM to zero, turing off the motor. , LOGGING the ADC values and the state in the memory
	READOUT : dump the memory, and live adc values on the terminal. no Logging while doing this.

 ---------------- Log record ----------------
   8 bytes:
   [0] MAGIC  // when dumping the flash, we check the first byte to be equal to MAGIC
   [1] SEQ_L
   [2] SEQ_H
   [3] ADC_L
   [4] ADC_H
   [5] STATE
   [6] CRCxor
   [7] DUMMY
*/

/* Private variables ---------------------------------------------------------*/
// tim1 to generate the pwm for the motor
//tim2 to sample adc each 100 ms

/* USER CODE BEGIN PV */

volatile system_state g_state = IDLE;
volatile uint16_t adc_threshold = 1000;
volatile uint16_t pwm_default = 30, pwm = 200, arr=0;
volatile uint16_t adc;
volatile uint8_t control_live_freq = 0;
// Terminal line buffer
static char rx_ch, rx_ch_fpga;
static char g_line[64];
static uint32_t g_line_len = 0;
static volatile uint8_t g_line_ready = 0;

volatile uint8_t g_sample_due = 0; // timer2 set this every 100ms to one, used to have less memory appending.
volatile uint8_t first_time_readout = 1;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/

static drv_status_t DRV_uarts_init(void);
static void fpga_uart_process(void);
static void terminal_uart_process(void);
static void terminal_process_character(char c);

//static void MX_ADC1_Init(void);

/* USER CODE BEGIN PFP */
void terminal_start(void);
void term_write(const char *s);
void term_writeln(const char *s);
static uint16_t adc_read_once(void);
static void enter_idle(void);
static void enter_off(void);
static void enter_on(void);


uint8_t data1[2];
volatile uint32_t fail_point = 1;

static void enter_readout(void);

static void strtoupper_inplace(char *s);

static void print_help(void);
static void cmd_status(void);
static void handle_line(char *s);

drv_status_t status_gpio, status_uart, status_timer1, status_timer2, status_spi, status_i2c, first_check_ads ;
clock_status_t clock_status ;
timebase_status_t timebase_status;


int main(void)
{
  

  /* Configure the system clock */
  //SystemClock_Config();
	clock_status = clock_init();
	
	timebase_status = timebase_init();

	// needed to clarify the grouping the nvic should use
	NVIC_SetPriorityGrouping(3U);

  /* Initialize all configured peripherals */
	status_gpio = board_gpio_init();
	
	status_uart = DRV_uarts_init();
	


 // MX_I2C1_Init();
	status_i2c =i2c1_init();
	first_check_ads = ADS1115_Init();


  //MX_SPI1_Init();
	
	status_spi = spi1_init();
  //MX_TIM1_Init();
	

	
	status_timer1 = tim1_pwm_init();
	
/*
 * Start with motor PWM at zero.
 */
    tim1_pwm_set_compare(0U);
    tim1_pwm_start();
	
	status_timer2 = tim2_periodic_init(5U);
	
	 tim2_periodic_start();
	
  //HAL_GPIO_WritePin(SPI_SELECT_Port, SPI_SELECT_Pin, GPIO_PIN_SET);

  FlashLog_Init();

  FlashLog_Reset();

  enter_idle();

 // HAL_UART_Receive_IT(&huart2, &rx_ch, 1);
 // HAL_UART_Receive_IT(&huart1, &rx_ch_fpga, 1);
  terminal_start();
  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
 // Process command line
		
 fpga_uart_process();
		
 terminal_uart_process();
		
  if (g_line_ready) {
    g_line_ready = 0;
    handle_line(g_line);
  }
	
	
  if (tim2_periodic_take_event()) // every 100 ms
  {

    adc = adc_read_once();

    FlashLog_Append(adc, g_state);

    if (g_state == IDLE)
    {
      if (adc >= adc_threshold)
      {
        tim1_pwm_set_compare((uint16_t)(((uint32_t)adc * tim1_pwm_get_arr()) / 4095U));
      }
      else
      {
        tim1_pwm_set_compare(0);
      }
    }
		if (g_state == READOUT) {
				if(first_time_readout){
						FlashLog_Flush();
						FlashLog_DumpUART();
						first_time_readout = 0;
						}
			
				if(control_live_freq >= 20) { // every two seconds
						control_live_freq = 0;
						char buf[50];
						sprintf( buf,"LIVE,%lu,%u,%u,1\r\n", 0UL, (unsigned)adc, (unsigned)g_state);
						uart_transmit_string(USART2,buf,100);
						//g_state = IDLE;
						//  dump flash records + live stream 
				} else {control_live_freq ++;}
    } else { first_time_readout = 1;}
		
    if (g_state == ON)
      tim1_pwm_set_compare(pwm_default);

    if (g_state == OFF)
      tim1_pwm_set_compare(0);
  }
}
}
  

static void fpga_uart_process(void)
{
    uint8_t received_byte;
		char s[30];

    /*
     * Process every USART1 byte already collected by interrupts.
     */
    while (uart_read_byte(USART1, &received_byte))
    {
        switch ((char)received_byte)
        {
            case 'A':
                enter_idle();
								sprintf(s, "FPGA commands IDLE\r\n");
								uart_transmit_string( USART2, s, 100);
                break;

            case 'B':
                enter_on();
								sprintf(s, "FPGA commands ON\r\n");
								uart_transmit_string( USART2, s, 100);
                break;

            case 'C':
                enter_off();
								sprintf(s, "FPGA commands OFF\r\n");
								uart_transmit_string( USART2, s, 100);
                break;

            case 'D':
                enter_readout();
								sprintf(s, "FPGA commands READOUT\r\n");
								uart_transmit_string( USART2, s, 100);
                break;

            default:
                /*
                 * Ignore unknown FPGA commands.
                 */
                break;
        }
    }
}



static void terminal_uart_process(void)
{
    uint8_t received_byte;

    /*
     * Stop processing more terminal characters once a complete command
     * is waiting. The command is handled by main before additional
     * buffered characters are consumed.
     */
    while ((!g_line_ready) &&
           uart_read_byte(USART2, &received_byte))
    {
        terminal_process_character((char)received_byte);
    }
}


static void terminal_process_character(char c)
{
    static uint8_t last_was_cr = 0U;
    uint8_t byte = (uint8_t)c;

    /*
     * Echo the character.
     *
     * This runs in main(), not inside the UART interrupt, so using
     * blocking transmission here is acceptable.
     */
    (void)uart_transmit(
        USART2,
        &byte,
        1U,
        10U);

    if (c == '\r')
    {
        last_was_cr = 1U;

        /*
         * Terminate the command as a C string.
         */
        g_line[g_line_len] = '\0';

        if (g_line_len > 0U)
        {
            g_line_ready = 1U;
        }

        g_line_len = 0U;

        term_write("\r\n> ");
    }
    else if (c == '\n')
    {
        /*
         * A terminal often sends CR followed by LF.
         * CR already completed the line, so ignore that LF.
         */
        if (last_was_cr)
        {
            last_was_cr = 0U;
        }
        else
        {
            g_line[g_line_len] = '\0';

            if (g_line_len > 0U)
            {
                g_line_ready = 1U;
            }

            g_line_len = 0U;

            term_write("\r\n> ");
        }
    }
    else
    {
        last_was_cr = 0U;

        if ((c == '\b') || ((uint8_t)c == 0x7FU))
        {
            /*
             * Backspace or Delete.
             */
            if (g_line_len > 0U)
            {
                g_line_len--;
            }
        }
        else
        {
            /*
             * Reserve one position for the terminating '\0'.
             */
            if (g_line_len < (sizeof(g_line) - 1U))
            {
                g_line[g_line_len] = c;
                g_line_len++;
            }
        }
    }
}



void terminal_start(void)
{
  
  term_writeln("Ready (terminal). Type HELP.");
  term_write("> ");
}

void term_write(const char *s)
{
  uart_transmit_string(USART2, s, 100);
}


void term_writeln(const char *s) //writes also next line 
{
  term_write(s);
  term_write("\r\n");
}



static uint16_t adc_read_once(void)
{
	 uint16_t v12;

    if (ADS1115_Read12Bit(&v12) == DRV_OK)
    {
        return v12;
    }

  return 0;
}



static void enter_idle(void)
{
  g_state = IDLE;
  //tim1_pwm_set_compare(0);;
}

static void enter_off(void)
{
  g_state = OFF;
  tim1_pwm_set_compare(0);;
}

static void enter_on(void)
{
  g_state = ON;
  tim1_pwm_set_compare(pwm_default);

}

static void enter_readout(void)
{
  g_state = READOUT;
  tim1_pwm_set_compare(0);;
  term_writeln("# readout_start");
  // later: dump flash, then stream live samples
}

static void strtoupper_inplace(char *s)
{
  for (; *s; s++) if (*s >= 'a' && *s <= 'z') *s = (char)(*s - 'a' + 'A');
}

static void print_help(void)
{
  term_writeln("Commands:");
  term_writeln("  ON");
  term_writeln("  RESET");
  term_writeln("  OFF");
  term_writeln("  READOUT");
  term_writeln("  STATUS");
  term_writeln("  PWM <0-255>");
  term_writeln("  THRESH <0-4095> (ADS1115 scaled to 12-bit)");
  term_writeln("  ADC (read ADS1115 A0 once)");
}

static void cmd_status(void)
{
	char buf[50];
sprintf(buf, "state=%u thresh=%u pwm=%u\r\n", (unsigned)g_state, (unsigned)adc_threshold, (unsigned)pwm_default);
uart_transmit_string(USART2,buf, 100);
}

static void handle_line(char *s)
{
  strtoupper_inplace(s);

  if (strcmp(s, "ON") == 0) { if (g_state != ON) enter_on(); return; }
  if (strcmp(s, "RESET") == 0) { enter_idle(); return; }
  if (strcmp(s, "OFF") == 0) { if (g_state != OFF) enter_off(); return; }
  if (strcmp(s, "READOUT") == 0) { if (g_state != READOUT) enter_readout(); return; }
  if (strcmp(s, "STATUS") == 0) { cmd_status(); return; }
  if (strcmp(s, "HELP") == 0) { print_help(); return; }

	if (strcmp(s, "ADC") == 0) {
    
		uint16_t mv, v12;
    char buf[80];

    if ((ADS1115_Read_Both_MV_12Bit(&mv, &v12) == DRV_OK) )
    {
        sprintf(buf, "ADC=%u, V=%u \r\n",
                (unsigned)v12,
                (unsigned)mv);
    }
    else
    {
        sprintf(buf, "ADS1115 read error\r\n");
    }

    uart_transmit_string(USART2,buf, 100);
    return;
}

  if (strncmp(s, "PWM ", 4) == 0) {
    int v = atoi(s + 4);
    if (v < 0) v = 0;
    if (v > 4095) v = 4095;
    pwm_default = (uint16_t)v;
					char buf[50];
sprintf(buf, "# PWM_DEFAULT=%u\r\n", (unsigned)pwm_default);
uart_transmit_string(USART2, buf, 100);
    if (g_state == ON) tim1_pwm_set_compare((uint8_t)pwm_default);  //only when the g_state is on the manual ON, we can set the pwm for motor by ourselves, when it is on the automatic mode, we can only set the adc threshold
    return;
  }

  if (strncmp(s, "THRESH ", 7) == 0) {
    int v = atoi(s + 7);
    if (v < 0) v = 0;
    if (v > 4095) v = 4095; // STM32 ADC is 12-bit
    adc_threshold = (uint16_t)v;
							char buf[50];
sprintf(buf, "# ADC_THRESHOLD=%u\r\n", (unsigned)adc_threshold);
uart_transmit_string(USART2,buf, 100);
    return;
  }

  term_writeln("# unknown (type HELP)");
}





static drv_status_t DRV_uarts_init(void){
	
drv_status_t status;
	
uart_config_t uart1_config =
{
    .peripheral_clock_hz = clock_get_pclk2_hz(),
    .baud_rate           = 115200U,
    .parity              = DRV_UART_PARITY_EVEN,
    .irq_priority        = 5U
};

status = uart_init(USART1, &uart1_config);

if(status != DRV_OK) return status;

uart_config_t uart2_config =
{
    .peripheral_clock_hz = clock_get_pclk1_hz(),
    .baud_rate           = 115200U,
    .parity              = DRV_UART_PARITY_NONE,
    .irq_priority        = 5U
};
status = uart_init(USART2, &uart2_config);
if(status != DRV_OK) return status;

return DRV_OK;
}

void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
