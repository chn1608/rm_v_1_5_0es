#ifndef CHEN_CONFIG_BOARD_CONFIG_H
#define CHEN_CONFIG_BOARD_CONFIG_H

/* Single source of truth for pin, peripheral and scaling constants, V1.5.0ES.
 *
 * Every entry carries the evidence level from docs/GPIO_MAP.md:
 *   L0  fixed on the DM-MC-Board02 PCB, must follow the vendor schematic
 *   L1  wired and confirmed by a human
 *   L2  planned / not usable, free to re-plan
 *
 * ES deviations from the V1.5.0 vehicle build (see docs/HARDWARE_INTERFACE.md):
 *   - no K1/K2 voltage feedback: PA4/PA6 only exist on the camera connector
 *     (V3.2 §0.2), so the ADC sequence is two ranks, not four
 *   - PC4 measures the board VIN only, which is the ST-Link logic rail in ES;
 *     it never authorises motion and never trips a pack voltage fault
 */

/* ---- L0: on-board LCD module (DM_TFT-V1.1, ST7789V2, 240x280) ---------- */
#define BOARD_LCD_SPI_INSTANCE 1
#define BOARD_LCD_SCK_PIN 3u          /* PB3  SPI1_SCK  */
#define BOARD_LCD_MOSI_PIN 7u         /* PD7  SPI1_MOSI */
#define BOARD_LCD_CS_PORT 'E'
#define BOARD_LCD_CS_PIN 15u          /* PE15 */
#define BOARD_LCD_DC_PORT 'D'
#define BOARD_LCD_DC_PIN 10u          /* PD10 */
#define BOARD_LCD_BLK_PORT 'B'
#define BOARD_LCD_BLK_PIN 10u         /* PB10 */
#define BOARD_LCD_RST_PORT 'B'
#define BOARD_LCD_RST_PIN 11u         /* PB11 */
#define BOARD_LCD_ROW_OFFSET 20u      /* visible glass starts at RAM row 20 */
#define BOARD_LCD_WIDTH 240u
#define BOARD_LCD_HEIGHT 280u

/* ---- L0: five-way keys on the LCD module ------------------------------ */
#define BOARD_KEY_ADC_CHANNEL 19u     /* PA5 = ADC1_INP19 */
#define BOARD_KEY_ADC_GPIO_PIN 5u     /* GPIOA */
#define BOARD_KEY_ADC_FULL_SCALE 4095u
#define BOARD_KEY_ADC_VREF_MV 3300u
#define BOARD_KEY_IDLE_MV 3300u
#define BOARD_KEY_DETECT_MV 3120u

/* Raw-count windows from the official DM-MC02 KEY example (see keys.h). */
#define BOARD_KEY_WIN_CENTER_MAX 200u
#define BOARD_KEY_WIN_RIGHT_MIN 700u
#define BOARD_KEY_WIN_RIGHT_MAX 1000u
#define BOARD_KEY_WIN_LEFT_MIN 1500u
#define BOARD_KEY_WIN_LEFT_MAX 1800u
#define BOARD_KEY_WIN_UP_MIN 2200u
#define BOARD_KEY_WIN_UP_MAX 2500u
#define BOARD_KEY_WIN_DOWN_MIN 2800u
#define BOARD_KEY_WIN_DOWN_MAX 3500u

/* ---- L0: debug UART (USART1) ------------------------------------------ */
#define BOARD_DEBUG_UART 1u
#define BOARD_DEBUG_TX_PIN 9u         /* PA9  */
#define BOARD_DEBUG_RX_PIN 10u        /* PA10 */

/* ---- L1: ATK-BLE02 on UART7 ------------------------------------------- */
#define BOARD_BLE_UART 7u
#define BOARD_BLE_TX_PIN 8u           /* PE8 */
#define BOARD_BLE_RX_PIN 7u           /* PE7 */
#define BOARD_BLE_LINK_PIN 14u        /* PD14, active low when connected */
#define BOARD_BLE_STA_PIN 15u         /* PD15, polarity not confirmed */

/* ---- L1: chassis motors (TB6612FNG) ----------------------------------- */
#define BOARD_MOTOR_PWM_A_PIN 0u      /* PA0  TIM5_CH1 (TIM2 reserved) */
#define BOARD_MOTOR_PWM_B_PIN 2u      /* PA2  TIM5_CH3 */
#define BOARD_MOTOR_AIN1_PIN 13u      /* PE13 */
#define BOARD_MOTOR_AIN2_PIN 14u      /* PE14 */
#define BOARD_MOTOR_BIN1_PIN 12u      /* PC12 */
#define BOARD_MOTOR_BIN2_PIN 11u      /* PC11 */
#define BOARD_MOTOR_STBY_PIN 10u      /* PC10 */
#define BOARD_MOTOR_PWM_PERIOD_TICKS 1000u  /* 20 kHz from 200 MHz / 1000 */

/* ---- L1: steering servo (LD-220MG) ------------------------------------ */
#define BOARD_SERVO_TIM_CHANNEL 1u    /* PE9  TIM1_CH1 */
#define BOARD_SERVO_PERIOD_US 20000u
#define BOARD_SERVO_TIMER_HZ 1000000u

/* ---- L1: power stage --------------------------------------------------- */
#define BOARD_RELAY_K1_PIN 1u         /* PE1, ULN IN1: 5V -> TB6612 VM */
#define BOARD_RELAY_K2_PIN 0u         /* PE0, ULN IN2: 16.8V -> UBEC */
/* Only one analogue channel besides the key ladder: the board VIN divider.
 * PA4/PA6 are NOT wired to any user header on this board (V3.2 C01). */
#define BOARD_VIN_ADC_CHANNEL 4u      /* PC4 = ADC1_INP4, board 100k/10k */
#define BOARD_VIN_ADC_PIN 4u
#define BOARD_ADC_RANKS 2u            /* VIN, key ladder */
/* The divider default for a 11:1 network on a 3.3 V reference. Diagnostic only
 * in ES: it does not measure the traction pack. */
#define BOARD_VIN_DIVIDER_NUM 11u
#define BOARD_VIN_DIVIDER_DEN 1u
/* There is no relay contact feedback on this hardware. Kept as an explicit
 * constant so the rest of the code cannot "remember" a value that never existed. */
#define BOARD_POWER_FEEDBACK_AVAILABLE 0

/* ---- L1 safety inputs -------------------------------------------------- */
#define BOARD_ESTOP_HEALTH_PIN 2u      /* PE2, 2NC dry contact, closed = healthy */
#define BOARD_REENABLE_PIN 3u          /* PE3, NO push button, closed = pressed */
#define BOARD_REENABLE_DEBOUNCE_MS 40u

/* Relay sequencing (V3.2 §6.6): servo already at 1500 us, then K2 -> 100 ms ->
 * K1 -> STBY. Opening is always K1 -> 100 ms -> K2. */
#define BOARD_RELAY_GAP_MS 100u

/* ---- L1: encoders ------------------------------------------------------ */
#define BOARD_ENC_LEFT_TIM 3          /* TIM3_CH1/CH2 = PB4/PB5, FT pins */
#define BOARD_ENC_RIGHT_TIM 4         /* TIM4_CH1/CH2 = PB6/PB7, FT pins */
#define BOARD_ENC_LEFT_A_PIN 4u
#define BOARD_ENC_LEFT_B_PIN 5u
#define BOARD_ENC_RIGHT_A_PIN 6u
#define BOARD_ENC_RIGHT_B_PIN 7u
#define BOARD_ENCODER_LINES 13u
#define BOARD_ENCODER_GEAR 90u
#define BOARD_ENCODER_COUNTS_PER_REV (BOARD_ENCODER_LINES * BOARD_ENCODER_GEAR * 4u) /* 4680 */
#define BOARD_WHEEL_DIAMETER_MM 65u   /* planned TT wheel, NOT measured: rpm only */

/* ---- motor datasheet (松甲 V1.0) --------------------------------------- */
#define BOARD_MOTOR_RATED_MV 6000
#define BOARD_MOTOR_STALL_MA 1300
#define BOARD_MOTOR_FREE_RPM 180
#define BOARD_MOTOR_SUPPLY_MV 5000

/* ---- stall guard ------------------------------------------------------- */
#define BOARD_STALL_PWM_PERMILLE 700
#define BOARD_STALL_MS 2000u
#define BOARD_STALL_RECOVER_MS 500u
#define BOARD_STALL_WINDOW_MS 10000u
#define BOARD_STALL_BUDGET_MS 5000u

/* ---- L0: board indicators (not driven by this project) ----------------- */
#define BOARD_BUZZER_PIN 15u          /* PB15 */
#define BOARD_USER_KEY_PIN 15u        /* PA15, active low */

/* ---- Scaling helpers --------------------------------------------------- */
#define BOARD_ADC_GAIN_MILLI 8864     /* 3300 mV * 11 / 4095 * 1000 */

#define BOARD_ADC_MV(raw, num, den) \
    ((int32_t)(((uint32_t)(raw) * BOARD_KEY_ADC_VREF_MV * (num)) / \
               (BOARD_KEY_ADC_FULL_SCALE * (den))))

#define BOARD_VIN_MV(raw) BOARD_ADC_MV((raw), BOARD_VIN_DIVIDER_NUM, BOARD_VIN_DIVIDER_DEN)

/* Servo travel. Defaults are the LD-220MG datasheet centre and a deliberately
 * narrow mechanical range; the real end stops are calibrated on the bench. */
#define BOARD_SERVO_MIN_US 500u
#define BOARD_SERVO_CENTER_US 1500u
#define BOARD_SERVO_MAX_US 2500u
#define BOARD_SERVO_MIN_MDEG (-90000)
#define BOARD_SERVO_CENTER_MDEG 0
#define BOARD_SERVO_MAX_MDEG 90000
#define BOARD_SERVO_SLEW_US_PER_TICK 8u

/* ---- Limits ------------------------------------------------------------ */
#define BOARD_MOTOR_LIMIT_PERMILLE 1000
#define BOARD_MOTOR_RAMP_STEP 40
#define BOARD_MOTOR_REVERSAL_TICKS 20u

/* ---- Local (LCD) jog --------------------------------------------------- */
#define BOARD_LOCAL_JOG_PERMILLE 300
#define BOARD_LOCAL_SERVO_STEP_US 20u

#endif
