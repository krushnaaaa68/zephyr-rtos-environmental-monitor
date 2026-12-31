#include<zephyr/kernel.h>
#include<zephyr/device.h>
#include<zephyr/devicetree.h>
#include<zephyr/drivers/sensor.h>
#include<zephyr/sys/printk.h>
#include <stdbool.h>
#include <zephyr/drivers/display.h>
#include <zephyr/display/cfb.h>
#include <stdio.h>
#include <zephyr/drivers/gpio.h>



#define delay_time 2000

#define DISPLAY_NODE DT_CHOSEN(zephyr_display)
#define SENSOR_NODE  DT_ALIAS(bme280_sensor)
#define LED0_NODE    DT_ALIAS(led0)

#define THRESHOLD_TEMP_LIMIT     30.0
#define THRESHOLD_HUMIDITY_LIMIT 60.0
#define THRESHOLD_PRESSURE_LIMIT 102.0

#define SENSOR_PRIORITY   5
#define MONITOR_PRIORITY  5
#define LED_PRIORITY      6
#define STACK_SIZE        2048

struct environment_data 
{
struct sensor_value temperature;
struct sensor_value humidity;
struct sensor_value pressure;

};
 
K_MUTEX_DEFINE(led_mutex);
K_SEM_DEFINE(led_sem,0,1);

static bool led_blink_enabled = false; 
 
K_MSGQ_DEFINE(environment_queue,sizeof(struct environment_data),4,4);

K_THREAD_STACK_DEFINE(sensor_stack,STACK_SIZE );
K_THREAD_STACK_DEFINE(monitor_stack,STACK_SIZE );
K_THREAD_STACK_DEFINE(led_stack,STACK_SIZE);

static struct k_thread led_thread_data;
static struct k_thread sensor_thread_data;
static struct k_thread monitor_thread_data;

static const struct device *bme280 = DEVICE_DT_GET(SENSOR_NODE);
static const struct device *display = DEVICE_DT_GET(DISPLAY_NODE);
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE,gpios); 

enum monitor_state{
NORMAL,
ALERT
};

static enum monitor_state get_state(
    const struct environment_data *data)
{
    if (sensor_value_to_double(&data->temperature) >= THRESHOLD_TEMP_LIMIT ||
        sensor_value_to_double(&data->humidity) >= THRESHOLD_HUMIDITY_LIMIT ||
        sensor_value_to_double(&data->pressure) >= THRESHOLD_PRESSURE_LIMIT)
    {
        return ALERT;
    }

    return NORMAL;
}

static const char *state_name(enum monitor_state state)
{
switch (state) {
    case NORMAL:
        return "NORMAL";

    case ALERT :
    return "ALERT";

    default:
        return "UNKNOWN";
    }

}

static void sensor_thread(void *a,void *b,void *c)
{

ARG_UNUSED(a);
ARG_UNUSED(b);
ARG_UNUSED(c);

while(1)
{

struct environment_data data;

int ret = sensor_sample_fetch(bme280);

if (ret == 0)
{
  ret = sensor_channel_get(bme280,SENSOR_CHAN_AMBIENT_TEMP,&data.temperature);
 
  if (ret == 0)
 {  
 ret = sensor_channel_get(bme280,SENSOR_CHAN_HUMIDITY,&data.humidity);
 
 }
 if(ret == 0)
 {
 ret = sensor_channel_get(bme280,SENSOR_CHAN_PRESS,&data.pressure);

 }

}

if(ret == 0)
{

 ret = k_msgq_put(&environment_queue,&data,K_NO_WAIT);

 if(ret != 0)
 {
 printk("queue is full\n");
 } }
 
else 
{
printk("sensor read failed : %d\n",ret);


}
 
 k_msleep(delay_time);

}


}

static void update_oled(const struct environment_data *data, enum monitor_state state)
{

char line[32];

cfb_framebuffer_clear(display,true);

snprintf(line,sizeof(line),"TEMP : %d C ",data->temperature.val1);
cfb_print(display,line,0,0);

snprintf(line, sizeof(line), "HUM: %d %%", data->humidity.val1);
cfb_print(display,line,0,16);

snprintf(line, sizeof(line), "PRESS: %d kPa", data->pressure.val1);
cfb_print(display,line,0,32);

snprintf(line, sizeof(line), "STATE: %s", state_name(state));
cfb_print(display,line,0,48);

cfb_framebuffer_finalize(display);  //after all this line print at atime

}



static void monitor_thread(void *a,void *b,void *c)
{
    ARG_UNUSED(a);
    ARG_UNUSED(b);
    ARG_UNUSED(c);
   
   enum monitor_state previous_state = NORMAL;
   bool first_reading = true;
   
   while(1)
   {   
   struct environment_data data;
   
   int ret = k_msgq_get(&environment_queue,&data,K_FOREVER);
   
   if( ret != 0)
   {
   continue;
   }
      printk("Temperature: %d.%06d C\n",data.temperature.val1,data.temperature.val2);

        printk("Humidity: %d.%06d %%RH\n",data.humidity.val1,data.humidity.val2);

        printk("Pressure: %d.%06d kPa\n",data.pressure.val1,data.pressure.val2);

   enum monitor_state current_state = get_state(&data);
   
   if (first_reading || current_state != previous_state)
  {
    k_mutex_lock(&led_mutex, K_FOREVER);

    if (current_state == ALERT)
    {
        led_blink_enabled = true;
    }
    else
    {
        led_blink_enabled = false;
    }

    k_mutex_unlock(&led_mutex);
    
    k_sem_give(&led_sem);
  }
   
   if(first_reading)
   {
   printk("INTIAL STATE IS :%s\n",state_name(current_state) );
   first_reading = false;
   }
   else if ( current_state != previous_state)
   {
   printk("TRANSITION FROM %s -----> %s \n",  state_name(previous_state),state_name(current_state) ); 
   }
   update_oled(&data, current_state);
   
   previous_state = current_state;
   
   }
   
}

static void led_thread(void *a,void *b,void *c)
{
ARG_UNUSED(a);  // comaplier does not give error like unused parameter 
ARG_UNUSED(b);
ARG_UNUSED(c);

while(1)
{
k_mutex_lock(&led_mutex, K_FOREVER);

bool blink = led_blink_enabled;

k_mutex_unlock(&led_mutex);

if( blink)
{
gpio_pin_toggle_dt(&led);
k_sem_take(&led_sem,K_MSEC(500) );


}else{

gpio_pin_set_dt(&led,1);
k_sem_take(&led_sem,K_FOREVER);

}


}

}






int main(void)
{
if(!device_is_ready(bme280) )
{
printk("DEVICE IS NOT READY \n");
return 0;
}

if (!device_is_ready(display)) {
    printk("OLED DEVICE IS NOT READY\n");
    return 0;
}

if(!gpio_is_ready_dt(&led) )
{

printk("LED IS NOT READY \n");
return 0;

}

int ret = gpio_pin_configure_dt(&led,GPIO_OUTPUT_ACTIVE);

if(ret<0)
{
printk("LED CONFIGURATION FAILED %d\n",ret);
return 0;
}


if(cfb_framebuffer_init(display) != 0)
{
printk("OLED FRAMEBUFFER IS FAILED \n");
return 0;

}

cfb_framebuffer_set_font(display,0); //select the font , that avalible on 0 index 
display_blanking_off(display);       //request that display not remains blanked 

k_thread_create(&sensor_thread_data,sensor_stack, K_THREAD_STACK_SIZEOF(sensor_stack) ,sensor_thread,NULL,NULL,NULL,SENSOR_PRIORITY ,0,K_NO_WAIT);

k_thread_create(&monitor_thread_data,monitor_stack,K_THREAD_STACK_SIZEOF(monitor_stack),monitor_thread,NULL,NULL,NULL, MONITOR_PRIORITY,0,K_NO_WAIT);

k_thread_create(&led_thread_data,led_stack,K_THREAD_STACK_SIZEOF(led_stack), led_thread,NULL,NULL,NULL,LED_PRIORITY,0,K_NO_WAIT);



return 0;

}



















