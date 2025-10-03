#include "button.h"
#include "configurations.h"

#if defined(IS_LEFT_CUP) && (defined(IS_4_2_BOARD) || defined(IS_4_3_BOARD))
#define BUTTON_2_GPIO           (PI_PAD_038)
#define BUTTON_1_GPIO           (PI_PAD_068)
#define BUTTON_0_GPIO           (PI_PAD_089)
#elif defined(IS_LEFT_CUP) && defined(IS_4_5_BOARD)
#define BUTTON_2_GPIO           (PI_PAD_038)
#define BUTTON_1_GPIO           (PI_PAD_005)
#define BUTTON_0_GPIO           (PI_PAD_089)
#else
#define BUTTON_1_GPIO           (PI_PAD_089)
#define BUTTON_0_GPIO           (PI_PAD_088)
#define BUTTON_2_GPIO           (PI_PAD_033)
#endif

#define PAIR_THRESHOLD          (750000)    // 0.75 seconds in microseconds
#define HOLD_THRESHOLD          (1500000)   // 1.5 seconds in microseconds
#define PRESSED_VALUE           (0xFF)
#define RELEASED_VALUE          (0x00)
#define STATE_MASK              (0x00FF)

#define DEBOUNCE_SAMPLES 20
#define PRESS_THRESHOLD 16    // At least 8 out of 10 must be "pressed"
#define DELAY_BETWEEN_BUTTON_READINGS 7500
#define REQUIRED_CONSECUTIVE_RELEASE_READINGS 8
#define MAX_RELEASE_ATTEMPTS_BEFORE_REWAIT 100  // Timeout protection
pi_evt_t pttPressTimeout;
pi_evt_t btnPressTimeout;
pi_evt_t pttReleaseTimeout;

typedef struct {
    uint16_t state;             // For debouncing
    uint8_t buttonIdx;          // Button identifier
    int gpioPad;                // GPIO pin for the button
    uint32_t pressStartTime;    // Start time when button is pushed
    uint32_t releaseTime;       // Time when button is released
    int timerRunning;           // Flag to check if timer is active
    int paired;                 // Flag for if a button is paired with another button
    int longhold;
    ButtonStatus func1;         // Function for when button is short pressed
    ButtonStatus func2;         // Funciton for when button is pressed for over HOLD_THRESHOLD seconds
} button_t;

button_t buttons[3] = {
    {0xfe00, 0, BUTTON_0_GPIO, 0, 0, 0, 0, 0, BUTTON_0_FUNCTION_1, BUTTON_0_FUNCTION_2},
    {0xfe00, 1, BUTTON_1_GPIO, 0, 0, 0, 0, 0, BUTTON_1_FUNCTION_1, BUTTON_1_FUNCTION_2},
    {0xfe00, 2, BUTTON_2_GPIO, 0, 0, 0, 0, 0, BUTTON_2_FUNCTION_1, BUTTON_2_FUNCTION_2}
};

// static for now... may need to extern
static int pttGpio = BUTTON_PTT_GPIO;
static int btn0Gpio = BUTTON_0_GPIO;
static int btn1Gpio = BUTTON_1_GPIO;
static int btn2Gpio = BUTTON_2_GPIO;
static pi_evt_t pttPressEvt;
static pi_evt_t btn0PressEvt;
static pi_evt_t btn1PressEvt;
static pi_evt_t btn2PressEvt;
static pi_evt_t pttReleaseEvt;
pi_evt_t pttPressNotif;
pi_evt_t btnPressNotif;
pi_evt_t pttReleaseNotif;
pi_evt_t pttLeftCupNotification;

int mostRecentTime(uint32_t time1, uint32_t time2) 
{
    if (time1 < time2) {
        return time2;
    } else {
        return time1;
    }
}

uint8_t isReleased(button_t button)
{
    return ((button.state & STATE_MASK) == RELEASED_VALUE) && (button.timerRunning);
}

uint8_t isInitialPress(button_t button)
{
    return ((button.state & STATE_MASK) == PRESSED_VALUE) && !(button.timerRunning);
}

void pairButtons(button_t *button1, button_t *button2)
{
    button1->paired = 1;
    button2->paired = 1;

    button1->longhold = 1;
    button2->longhold = 1;
}

void unpairButton(button_t *button)
{
    button->paired = 0;

    button->longhold = 0;
}

uint8_t isPaired(button_t button)
{
    return (button.paired == 1);
}

uint8_t bothButtonsHeld(button_t button1, button_t button2)
{
    return ((button1.timerRunning == 1 && button2.timerRunning == 1) && (!isPaired(button1) && !isPaired(button2)) && ((pi_time_get_us() - mostRecentTime(button1.pressStartTime, button2.pressStartTime)) >= PAIR_THRESHOLD));
}

ButtonStatus getButtonStatus() {
    volatile uint32_t gpioOutput;

    // Read GPIO states for all buttons
    for (int i = 0; i < 3; i++) {
        pi_gpio_pin_read(buttons[i].gpioPad, &gpioOutput);
        // Update state for debouncing
        buttons[i].state = (buttons[i].state << 1) | !(gpioOutput) | 0xfe00;

        buttons[i].releaseTime = pi_time_get_us() - buttons[i].pressStartTime;
        // Check if button is released
        if (isReleased(buttons[i]))
        {
            buttons[i].timerRunning = 0;
            // buttons[i].releaseTime = pi_time_get_us() - buttons[i].pressStartTime;
            if (isPaired(buttons[i]))
            {
                unpairButton(&buttons[i]);
            }
            else
            {
                // LOG_PRINT("Button %d released at %ld us.\n", buttons[i].buttonIdx, buttons[i].releaseTime);
                if (buttons[i].longhold == 1)
                {
                    buttons[i].longhold = 0;
                    return BUTTON_NOT_PRESSED;
                }
                else
                    return buttons[i].func1;
            }
        } 
        else if (isInitialPress(buttons[i])) 
        {
            buttons[i].pressStartTime = pi_time_get_us();
            buttons[i].timerRunning = 1;
        }
        else if (buttons[i].timerRunning == 1 && buttons[i].longhold == 0 && buttons[i].releaseTime > HOLD_THRESHOLD)
        {
            // currently only want to do longhold alt func for button 1, so if you want this feature for all, remove that part from the above if statement 
            buttons[i].longhold = 1;
            return buttons[i].func2;
        }
    }

    if (bothButtonsHeld(buttons[0], buttons[2]))
    {
        pairButtons(&buttons[0], &buttons[2]);
        return BUTTON_0_2_FUNCTION;
    }

    return BUTTON_NOT_PRESSED;
}

ButtonStatus determineButtonAction()
{
    // Reset button states for fresh detection
    for (int i = 0; i < 3; i++) {
        buttons[i].state = 0xfe00;
        buttons[i].timerRunning = 0;
        buttons[i].paired = 0;
        buttons[i].longhold = 0;
        buttons[i].pressStartTime = 0;
        buttons[i].releaseTime = 0;
    }
    
    int inactiveCycles = 0;
    const int MAX_INACTIVE_CYCLES = 8;
    
    while (inactiveCycles < MAX_INACTIVE_CYCLES) {
        volatile uint32_t gpioOutput;
        bool anyButtonActive = false;
        
        // Read GPIO states for all buttons and update debounce
        for (int i = 0; i < 3; i++) {
            pi_gpio_pin_read(buttons[i].gpioPad, &gpioOutput);
            buttons[i].state = (buttons[i].state << 1) | !(gpioOutput) | 0xfe00;
            
            if (buttons[i].timerRunning) {
                buttons[i].releaseTime = pi_time_get_us() - buttons[i].pressStartTime;
            }
        }
        
        // Check for meaningful button activity
        for (int i = 0; i < 3; i++) {
            if (buttons[i].timerRunning) {
                anyButtonActive = true;
                break;
            }
            
            uint8_t recentBits = buttons[i].state & 0x0F;
            if (recentBits != 0) {
                anyButtonActive = true;
                break;
            }
        }
        
        if (anyButtonActive) {
            inactiveCycles = 0;
        } else {
            inactiveCycles++;
        }
        
        // Check for button releases (normal single button actions)
        for (int i = 0; i < 3; i++) {
            if (isReleased(buttons[i])) {
                buttons[i].timerRunning = 0;
                
                if (isPaired(buttons[i])) {
                    unpairButton(&buttons[i]);
                } else {
                    if (buttons[i].longhold == 1) {
                        buttons[i].longhold = 0;
                        return BUTTON_NOT_PRESSED;
                    } else {
                        return buttons[i].func1;
                    }
                }
            }
        }
        
        // Check for initial button presses
        for (int i = 0; i < 3; i++) {
            if (isInitialPress(buttons[i]) && !buttons[i].timerRunning) {
                buttons[i].pressStartTime = pi_time_get_us();
                buttons[i].timerRunning = 1;
                anyButtonActive = true;
            }
        }
        
        // Check for single button long holds - return immediately when detected
        for (int i = 0; i < 3; i++) {
            if (buttons[i].timerRunning == 1 && 
                buttons[i].longhold == 0 && 
                buttons[i].releaseTime > HOLD_THRESHOLD) {
                
                buttons[i].longhold = 1;
                return buttons[i].func2; // Return immediately!
            }
        }
        
        // Check for button pairing - return immediately when detected
        if (bothButtonsHeld(buttons[0], buttons[2])) {
            pairButtons(&buttons[0], &buttons[2]);
            return BUTTON_0_2_FUNCTION; // Return immediately!
        }
        
        pi_time_wait_us(10000);
    }
    
    // printf("Button detection timeout - no activity for %d cycles\n", MAX_INACTIVE_CYCLES);
    return BUTTON_NOT_PRESSED;
}

void waitTillRelease()
{
    const int RELEASE_CONFIRMATION_CYCLES = 3; // Require 3 consecutive cycles of "all released"
    int consecutiveReleasedCycles = 0;
    
    while (consecutiveReleasedCycles < RELEASE_CONFIRMATION_CYCLES) {
        pi_time_wait_us(10000); // 10ms polling
        bool allReleased = true;
        
        // Check if any buttons are still pressed
        for (int i = 0; i < 3; i++) {
            volatile uint32_t gpioOutput;
            pi_gpio_pin_read(buttons[i].gpioPad, &gpioOutput);
            if (gpioOutput == 0) { // Button still pressed
                allReleased = false;
                break;
            }
        }
        
        if (allReleased) {
            consecutiveReleasedCycles++;
        } else {
            consecutiveReleasedCycles = 0; // Reset counter if any button is still pressed
        }
    }
    
    // printf("All buttons confirmed released after %d confirmation cycles\n", RELEASE_CONFIRMATION_CYCLES);
}

void btnPressCallback(void * arg)
{
    int gpio = (int)arg;
    pi_gpio_pin_task_remove(gpio); // Disable further interrupts till this one is handled

    #ifdef IS_LEFT_CUP
        if (gpio == BUTTON_0_GPIO || gpio == BUTTON_1_GPIO || gpio == BUTTON_2_GPIO)
        {
            pi_evt_push(&btnPressNotif);
        }
    #else // Right Cup
        if (gpio == BUTTON_PTT_GPIO)
        {
            pi_evt_push(&pttPressNotif);
        }
    #endif
}

void btnReleaseCallback(void * arg)
{
    int gpio = (int)arg;
    pi_gpio_pin_task_remove(gpio); // Disable further interrupts till this one is handled

    #ifdef IS_LEFT_CUP
    #else // Right Cup
        if (gpio == BUTTON_PTT_GPIO)
        {
            pi_evt_push(&pttReleaseNotif);
        }
    #endif
}

void configurePttPin()
{
    pi_pad_function_set(BUTTON_PTT_GPIO, PI_PAD_FUNC1);

    pi_gpio_flags_e flags = PI_GPIO_INPUT | PI_GPIO_DRIVE_STRENGTH_LOW | PI_GPIO_PULL_UP;
    pi_gpio_pin_configure(BUTTON_PTT_GPIO, flags);
    configureFallTrigger();

    // todo: possible that button is pressed when system starts, you're waiting for a fall edge that won't come until button is released and pressed again. (not that big a deal)
}

void btnPressTimeoutCallback(void *arg)
{
    pi_gpio_pin_task_remove(BUTTON_PTT_GPIO); // disable press interrupts since we are bypassing wait.
    #ifdef IS_LEFT_CUP
    pi_evt_push(&btnPressNotif);
    #else
    pi_evt_push(&pttPressNotif);
    #endif
}

void configureBtnPressTimeoutTrigger()
{
    pi_evt_callback_no_irq_init(&btnPressTimeout, btnPressTimeoutCallback, NULL);
    pi_evt_push_delayed_us(&btnPressTimeout, 30E6); // timeout after 30 seconds so that it will check the btns in case there is something missing. (but if they really are just transmitting for a long time then keep the loop going)
}

void configurePwrBtnFallTrigger()
{
    pi_evt_callback_irq_init(&btn1PressEvt, btnPressCallback, (void *)btn1Gpio);
    pi_gpio_pin_task_add(btn1Gpio, &btn1PressEvt, PI_GPIO_NOTIF_FALL);
}

void configureUpDwnBtnsFallTrigger()
{
    pi_evt_callback_irq_init(&btn0PressEvt, btnPressCallback, (void *)btn0Gpio);
    pi_gpio_pin_task_add(btn0Gpio, &btn0PressEvt, PI_GPIO_NOTIF_FALL);

    pi_evt_callback_irq_init(&btn2PressEvt, btnPressCallback, (void *)btn2Gpio);
    pi_gpio_pin_task_add(btn2Gpio, &btn2PressEvt, PI_GPIO_NOTIF_FALL);
}

void configureLeftFallTrigger()
{
    pi_evt_cancel_delayed_us(&btnPressTimeout); // Cancel timeout event
    pi_evt_sig_init(&btnPressNotif);     

    configureBtnPressTimeoutTrigger();
    configurePwrBtnFallTrigger();
    configureUpDwnBtnsFallTrigger();
}

void configureFallTrigger()
{
    pi_evt_cancel_delayed_us(&pttPressTimeout); // Cancel timeout event

    pi_evt_sig_init(&pttPressNotif);     

    pi_evt_callback_no_irq_init(&pttPressTimeout, btnPressTimeoutCallback, NULL);
    pi_evt_push_delayed_us(&pttPressTimeout, 60000000); // timeout after 60 seconds so that it will check the ptt gpio incase there is something missing. (but if they really are just transmitting for a long time then keep the loop going)
    
    pi_evt_callback_irq_init(&pttPressEvt, btnPressCallback, (void *)pttGpio);
    pi_gpio_pin_task_add(BUTTON_PTT_GPIO, &pttPressEvt, PI_GPIO_NOTIF_FALL);
}

void pttReleaseTimeoutCallback(void *arg)
{
    pi_gpio_pin_task_remove(BUTTON_PTT_GPIO); // disable release interrupts since we are bypassing wait.
    pi_evt_push(&pttReleaseNotif);
}

void configureRiseTrigger()
{
    pi_evt_cancel_delayed_us(&pttReleaseTimeout); // Cancel timeout event
    
    pi_evt_sig_init(&pttReleaseNotif);
    
    pi_evt_callback_no_irq_init(&pttReleaseTimeout, pttReleaseTimeoutCallback, NULL);
    pi_evt_push_delayed_us(&pttReleaseTimeout, 10000000); // timeout after 10 seconds so that it will check the ptt gpio incase there is something missing. (but if they really are just transmitting for a long time then keep the loop going)
    
    pi_evt_callback_irq_init(&pttReleaseEvt, btnReleaseCallback, (void *)pttGpio);
    pi_gpio_pin_task_add(BUTTON_PTT_GPIO, &pttReleaseEvt, PI_GPIO_NOTIF_RISE);
}

/**
 * @brief Count number of set bits in the bottom N bits
 */
int countPressedSamples(uint16_t buttonState, int numBits)
{
    int count = 0;
    for (int i = 0; i < numBits; i++) {
        if (buttonState & (1 << i)) {
            count++;
        }
    }
    return count;
}

bool confirmPress(int gpio)
{
    volatile uint16_t buttonState = 0xfe00;  // Initialize shift register
    
    // Take 20 samples
    for (int i = 0; i < DEBOUNCE_SAMPLES; i++) {
        volatile uint32_t gpiorad;
        pi_gpio_pin_read(gpio, &gpiorad);
        
        // Shift register: shift left, add new sample (inverted), OR with 0xfe00
        buttonState = (buttonState << 1) | !(gpiorad) | 0xfe00;
        
        if (i < (DEBOUNCE_SAMPLES - 1)) {
            pi_time_wait_us(DELAY_BETWEEN_BUTTON_READINGS);
        }
    }
    
    // Count how many of the bottom 20 bits are "pressed" (1)
    int pressedCount = countPressedSamples(buttonState, DEBOUNCE_SAMPLES);
    
    // Need at least 16 out of 20 to be pressed
    return (pressedCount >= PRESS_THRESHOLD);
}

bool confirmRelease(int gpio)
{
    int consecutiveReleased = 0;
    int totalAttempts = 0;
    
    while (consecutiveReleased < REQUIRED_CONSECUTIVE_RELEASE_READINGS && totalAttempts < MAX_RELEASE_ATTEMPTS_BEFORE_REWAIT) {
        volatile uint32_t gpiorad;
        pi_gpio_pin_read(gpio, &gpiorad);
        
        if (gpiorad == 1) {  // Button is released (GPIO high due to pull-up)
            consecutiveReleased++;
        } else {  // Button is still pressed (GPIO low)
            consecutiveReleased = 0;  // Reset counter, start over
        }
        
        totalAttempts++;
        
        if (consecutiveReleased < REQUIRED_CONSECUTIVE_RELEASE_READINGS) {
            pi_time_wait_us(DELAY_BETWEEN_BUTTON_READINGS);  // 7.5ms delay between samples
        }
    }
    
    // Success if we got 8 consecutive released readings
    return (consecutiveReleased >= REQUIRED_CONSECUTIVE_RELEASE_READINGS);
}

void configurePttThreadNotification()
{
    pi_evt_sig_init(&pttLeftCupNotification);
}

void configureButtonPins()
{
    pi_pad_function_set(BUTTON_1_GPIO, PI_PAD_FUNC1);
    pi_gpio_flags_e flags = PI_GPIO_INPUT | PI_GPIO_DRIVE_STRENGTH_LOW | PI_GPIO_PULL_UP;
    pi_gpio_pin_configure(BUTTON_1_GPIO, flags);

    pi_pad_function_set(BUTTON_0_GPIO, PI_PAD_FUNC1);
    flags = PI_GPIO_INPUT | PI_GPIO_DRIVE_STRENGTH_LOW | PI_GPIO_PULL_UP;
    pi_gpio_pin_configure(BUTTON_0_GPIO, flags);

    pi_pad_function_set(BUTTON_2_GPIO, PI_PAD_FUNC1);
    flags = PI_GPIO_INPUT | PI_GPIO_DRIVE_STRENGTH_LOW | PI_GPIO_PULL_UP;
    pi_gpio_pin_configure(BUTTON_2_GPIO, flags);

    configureLeftFallTrigger();
}