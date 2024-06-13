#include "table_controller.hpp"

static const char *TAG = "MDS";

TableController::TableController()
{
    ESP_LOGD(TAG, "TableController object created");
}

void TableController::begin(int in1, int in2, int in3, int in4, int SDA, int SCL)
{

    stepper.reset(new CheapStepper(in1, in2, in3, in4));

    Wire.begin(SDA, SCL);
    Wire.setClock(800000);
    tab_command_queue = xQueueCreate(tab_command_queue_len, sizeof(tab_queue_message));

    BaseType_t rV = xTaskCreatePinnedToCore(task, "Rotary Table Controller", 1024 * 4, this, 2, NULL, ARDUINO_RUNNING_CORE);
    if (rV != pdPASS)
    {
        ESP_LOGD(TAG, "Task \"Rotary Table Controller\" not created");
    }
    ESP_LOGD(TAG, "Task \"Rotary Table Controller\" created");

    rV = xTaskCreatePinnedToCore(controlTask, "Rotary Table Controller control loop", 1024 * 4, this, 3, (TaskHandle_t *)&controlTask_h, ARDUINO_RUNNING_CORE);
    if (rV != pdPASS)
    {
        ESP_LOGD(TAG, "Task \"Rotary Table Controller control loop\" not created");
    }
    ESP_LOGD(TAG, "Task \"Rotary Table Controller control loop\" created");
}

void TableController::controlTask(void *pvParameters)
{

    TableController *controller = (TableController *)pvParameters;

    controller->controlLoop();
}

void TableController::task(void *pvParameters)
{

    TableController *controller = (TableController *)pvParameters;

    controller->loop();
}

void TableController::loop()
{
    stepper->setRpm(24);
    encoder.setDirection(1);
    encoder.setOffset(ENCODER_OFFSET);
    vTaskDelay(100 / portTICK_PERIOD_MS);
    ESP_LOGD(TAG, "Delay is: %d", stepper->getDelay());
    uint64_t timer_period = stepper->getDelay();
    Timer0_Cfg = timerBegin(0, 80, true);
    timerAttachInterrupt(Timer0_Cfg, &Timer0_ISR, false);
    timerAlarmWrite(Timer0_Cfg, timer_period, true);
    timerAlarmEnable(Timer0_Cfg);

    auto t1 = micros();
    pos_angular = round(encoder.readAngle() * AS5600_RAW_TO_DEGREES);
    target_pos_angular = pos_angular;
    auto t2 = micros();

    ESP_LOGD(TAG, "Angle acquisition time is: %d us", t2 - t1);

    while (1)
    {
        tab_queue_message tab_queue_mess;
        if (xQueueReceive(tab_command_queue, &tab_queue_mess, 0) == pdTRUE)
        {
            ESP_LOGI(TAG, "Command received: %i, value received: %i", tab_queue_mess.command, tab_queue_mess.value);

            switch (tab_queue_mess.command)
            {
            case TableController::tab_command::STOP:
                target_pos_angular = pos_angular;
                break;
            case TableController::tab_command::ROTATE_TO:
            {
                if (tab_queue_mess.value > 360 || tab_queue_mess.value < 0)
                    break;
                target_pos_angular = tab_queue_mess.value;
                direction = tab_queue_mess.dir;
                move = true;
            }
            break;
            case TableController::tab_command::ROTATE:
            {
                if (tab_queue_mess.value > 360 || tab_queue_mess.value < 0)
                    break;

                direction = tab_queue_mess.dir;
                if (direction)
                    target_pos_angular += tab_queue_mess.value;
                else
                    target_pos_angular -= tab_queue_mess.value;

                if (target_pos_angular >= 0)
                    target_pos_angular = target_pos_angular % 360;
                else
                    target_pos_angular = 360 + target_pos_angular % 360;

                move = true;
            }
            break;
            case TableController::tab_command::CONSTANT_ROTATE:
            {

                target_pos_angular = 400;
                direction = tab_queue_mess.dir;
                move = true;
            }
            break;
            default:
                break;
            }
        }

        vTaskDelay(100 / portTICK_PERIOD_MS);

        // ESP_LOGD(TAG, "Loop table");
    }
}

void TableController::controlLoop()

{
    static uint8_t i = 0;
    static bool moved = false;

    while (1)
    {
        auto ulNotificationValue = ulTaskNotifyTake(
            pdTRUE,
            portMAX_DELAY);
        if (ulNotificationValue == 1)
        {
            // /* The transmission ended as expected. */
            pos_angular = round(encoder.readAngle() * AS5600_RAW_TO_DEGREES);
            pos_angular = pos_angular % 360;

            if (pos_angular == target_pos_angular && move && moved)
            {
                move = false;
                moved = false;
                i = 0;
            }
            if (move)
            {

                if (direction)
                    stepper->stepCW();
                else
                    stepper->stepCCW();
                i++;
            }

            if (moved == false && i > 200)
            {
                moved = true;
                i = 0;
            }
            //  auto t1 = micros();

            // pos_angular = round(encoder.readAngle() * AS5600_RAW_TO_DEGREES);
            // auto t2 = micros();

            // ESP_LOGD(TAG, "Angle acquisition time is: %d us", t2 - t1);
        }
    }
}

void TableController::Timer0_ISR()
{

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    /* Notify the task that the transmission is complete. */
    vTaskNotifyGiveFromISR(controlTask_h, &xHigherPriorityTaskWoken);

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}