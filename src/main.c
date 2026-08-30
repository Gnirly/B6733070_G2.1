#include <stdio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <driver/gpio.h>
#include "sdkconfig.h"
#include "esp_log.h"
#include <esp_adc/adc_oneshot.h>
#include "driver/ledc.h"

#define LED1 2
#define LED2 23
#define LED3 22

#define ADC_PIN ADC_CHANNEL_7
#define ADC_UNIT ADC_UNIT_1
#define ADC_BITWIDTH ADC_BITWIDTH_10
#define ADC_ATTEN ADC_ATTEN_DB_12

#define LEDC_MODE LEDC_LOW_SPEED_MODE 
#define LEDC_CHANNEL LEDC_CHANNEL_6 
#define LEDC_TIMER LEDC_TIMER_0 
#define LEDC_RESOLUTION LEDC_TIMER_8_BIT 
#define LEDC_FREQUENCY 1820 
gpio_num_t SW1 = (gpio_num_t)4;

adc_oneshot_unit_handle_t adc_handle;
TaskHandle_t blinkLEDHandle = NULL;
TaskHandle_t led3BlinkHandle = NULL;
int sw_flag = 0;

static void config_led(void){
  gpio_reset_pin(LED1);
  gpio_set_direction(LED1, GPIO_MODE_INPUT_OUTPUT);
  gpio_reset_pin(LED3);
  gpio_set_direction(LED3, GPIO_MODE_INPUT_OUTPUT);
  gpio_set_level(LED3, 0);

}
static void config_sw(void){
 gpio_set_direction(SW1, GPIO_MODE_INPUT);
 gpio_pullup_en(SW1);
 gpio_pulldown_dis(SW1);
 gpio_set_intr_type(SW1, GPIO_INTR_NEGEDGE);
}
static void config_adc(void){
  adc_oneshot_unit_init_cfg_t init_config = {
    .unit_id = ADC_UNIT,
    .clk_src = ADC_RTC_CLK_SRC_DEFAULT,
 };
   ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config, &adc_handle));
    adc_oneshot_chan_cfg_t config = {
      .bitwidth = ADC_BITWIDTH,
      .atten = ADC_ATTEN,
 };
  ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_handle, ADC_PIN, &config)
 );

}

void blinkLED (void*parameter){
  while (1) {
    gpio_set_level(LED1, 1);
    vTaskDelay(600 / portTICK_PERIOD_MS);
    gpio_set_level(LED1, 0);
    vTaskDelay(600 / portTICK_PERIOD_MS);
 }
}

void getAdcGenPwm (void*parameter){
  int adc_value;
  int pwm_value;

  ledc_timer_config_t ledc_timer = {
    .speed_mode = LEDC_MODE,
    .timer_num = LEDC_TIMER,
    .duty_resolution = LEDC_RESOLUTION,
    .freq_hz = LEDC_FREQUENCY,
    .clk_cfg = LEDC_AUTO_CLK
 };
 ESP_ERROR_CHECK(ledc_timer_config(&ledc_timer));
  ledc_channel_config_t ledc_channel = {
    .gpio_num = LED2,
    .speed_mode = LEDC_MODE,
    .channel = LEDC_CHANNEL,
    .intr_type = LEDC_INTR_DISABLE,
    .timer_sel = LEDC_TIMER,
    .duty = 0,
    .hpoint = 0  
 };
ESP_ERROR_CHECK(ledc_channel_config(&ledc_channel));

  while (1) {
      ESP_ERROR_CHECK(adc_oneshot_read(adc_handle, ADC_PIN, &adc_value));
      ESP_LOGI("ADC", " -> %d", adc_value);
      pwm_value = adc_value * 255 / 1023;  // Scale ADC value to PWM range
      ESP_ERROR_CHECK(ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, pwm_value));
      ESP_ERROR_CHECK(ledc_update_duty(LEDC_MODE, LEDC_CHANNEL));
      ESP_LOGI("PWM", "Value: %d", pwm_value);
      vTaskDelay(pdMS_TO_TICKS(500));
    }
}


void ledState (void*parameter){

  while (1) {
    int readLED = gpio_get_level(LED1);
    if(readLED == 1)
    {
    ESP_LOGI("LED1"," -> ON");
    }
    else
    {
    ESP_LOGI("LED1"," -> OFF");
    }
    vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
void led3blink(void*parameter){
 while (1)
 {
 gpio_set_level(LED3, 1);
 vTaskDelay(100 / portTICK_PERIOD_MS);
 gpio_set_level(LED3, 0);
 vTaskDelay(100 / portTICK_PERIOD_MS);
 }
}
static void IRAM_ATTR SW1_ISR(void *arg)
  {
 sw_flag = 1;
}

void app_main(void)
{
  config_led();
  config_sw();
  config_adc();

  xTaskCreatePinnedToCore(
    blinkLED,
    "Task One",
    2048,
    NULL,
    5,
    NULL,
    1
    );
  xTaskCreatePinnedToCore(
    ledState,
    "Task Two",
    2048,
    NULL,
    3,
    NULL,
    1
    );
  xTaskCreatePinnedToCore(
    getAdcGenPwm,
    "Task Three",
    2048,
    NULL,
    2,
    NULL,
    1
    );
  xTaskCreatePinnedToCore(
    led3blink, 
    "Task Four", 
    2048, 
    NULL, 
    3,
    &led3BlinkHandle, 
    1);

  vTaskSuspend(led3BlinkHandle);
  gpio_install_isr_service(0);
  gpio_isr_handler_add(SW1, SW1_ISR, NULL);
  while (1)
 {
    if (sw_flag == 1)    
 {
      sw_flag = 0;
      if (eTaskGetState(blinkLEDHandle) == eSuspended)
 {
        vTaskResume(blinkLEDHandle);
        vTaskSuspend(led3BlinkHandle);
        gpio_set_level(LED3, 0);
 }
      else
 {
        vTaskSuspend(blinkLEDHandle);
        vTaskResume(led3BlinkHandle);
 }
 }
  vTaskDelay(50 / portTICK_PERIOD_MS);
 }
} 

