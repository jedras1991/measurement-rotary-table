#ifndef TABLE_CONTROLLER_H
#define TABLE_CONTROLLER_H

#include <Arduino.h>
#include <stdlib.h>
#include <memory>
#include <cmath>


#include <CheapStepper.h>
#include  <AS5600.h>

const float GEAR_RATIO{5.66666666667};

const float ENCODER_OFFSET{0}; //degrees, used to match pointed position with scale on the base

class TableController {
public:
enum tab_command {
    
    STOP,
    ROTATE_TO,
    ROTATE,
    CONSTANT_ROTATE
};

hw_timer_t *Timer0_Cfg = NULL;


TableController();
void begin(int in1, int in2, int in3, int in4, int SDA, int SCL);

 QueueHandle_t tab_command_queue;



struct tab_queue_message{
    tab_command command;
    int32_t value;
    bool dir;
};



int8_t direction = false;
bool move = false;
 uint16_t MOTOR_STEPS ;
 uint16_t MICROSTEPS;


static void task(void* pvParameters);
static void controlTask(void* pvParameters);

inline static  volatile TaskHandle_t controlTask_h;

void loop();
void controlLoop();

void static IRAM_ATTR Timer0_ISR();


static const uint8_t tab_command_queue_len = 5;


std::unique_ptr<CheapStepper> stepper;
AS5600 encoder;
int pos_angular = 0; //degrees
int target_pos_angular = 0;


};

























#endif 