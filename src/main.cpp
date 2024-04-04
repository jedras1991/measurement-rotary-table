#include <Arduino.h>
#include <map>
#include <stdlib.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <ESPRandom.h>
#include "table_controller.hpp"
#include "BluetoothSerial.h"


#if CONFIG_FREERTOS_UNICORE
static const BaseType_t app_cpu = 0;
#else
static const BaseType_t app_cpu = 1;
#endif

static const char *TAG = "Main";




const uint16_t PIN_SDA{21};
const uint16_t PIN_SCL{22};


const uint16_t IN1{26};
const uint16_t IN2{27};
const uint16_t IN3{14};
const uint16_t IN4{12};

TableController table;



#define BTSERIAL;

#ifdef BTSERIAL
BluetoothSerial Remote;
#else
HardwareSerial Remote = Serial;
#endif



#define myPrint(x) Remote.print(x); Serial.print(x);

#define myPrintln(x) Remote.println(x); Serial.println(x);


std::string command;


Preferences flash;

String uuidS;

void sendHeartBeat(void *parameter)
{
 
  ESP_LOGI(TAG, "Send running on core:  %i with priority: %i", xPortGetCoreID(),uxTaskPriorityGet(NULL));

  JsonDocument doc;
  while (1)
  {
    doc["Heartbeat"]["device"] = "Rotary Table";

    doc["Heartbeat"]["pos"] = table.pos_angular;


    String hb;
    serializeJson(doc, hb);
    hb.concat("\r\n");
    // Remote.print(hb);
   myPrint(hb);
    vTaskDelay(100 / portTICK_PERIOD_MS);
  }
}

void receiveCommands(void *parameter)
{
  ESP_LOGI(TAG, "Receive running on core: %i with priority: %i", xPortGetCoreID(), uxTaskPriorityGet(NULL));

  while ((1))
  {
    JsonDocument doc;

    DeserializationError error = deserializeJson(doc, Remote);
    // Remote.println("TEST");
    // ESP_LOGE(TAG, "test_esp_log");

    if (error)
    {
      ESP_LOGE(TAG, "deserializeJson() failed: %s", error.c_str());
    }
    else
    {
      String resp;
      bool dirB  = false;
      if (doc.containsKey("Dir"))
  {

     const char* dir = doc["Dir"];
       
        if( !strcmp(dir,"CW")){
          dirB = false;


        }
        else if(!strcmp(dir,"CCW")){

          dirB = true;


        }

  }

      if (doc.containsKey("Rotate"))
      {
        int pos = doc["Rotate"];
        
        ESP_LOGI(TAG, "Received Rotate command with value: %i", pos);
       struct TableController::tab_queue_message mess = {
            .command =TableController::tab_command::ROTATE ,
            .value = pos,
            .dir = dirB
            };

          xQueueSend(table.tab_command_queue, &mess, 1000 / portTICK_PERIOD_MS);

      resp = "Rotating";
      }
      else if (doc.containsKey("RotateTo"))
      {
         int val = doc["RotateTo"];
        ESP_LOGI(TAG, "Received RotateTo command with value: %i", val);
      struct  TableController::tab_queue_message mess = {
            .command = TableController::tab_command::ROTATE_TO,
            .value = val,
               .dir = dirB
            };
  
        xQueueSend(table.tab_command_queue, &mess, 1000 / portTICK_PERIOD_MS);
 
      resp = "Rotating to";

      }
       else if (doc.containsKey("Stop"))
      {
        ESP_LOGI(TAG, "Received Stop command");
      struct  TableController::tab_queue_message mess = {
            .command = TableController::tab_command::STOP,
            };
   
        xQueueSend(table.tab_command_queue, &mess, 1000 / portTICK_PERIOD_MS);
   
      resp = "Stopping";

      }
    
    resp.concat("\r\n");

    myPrint(resp);

    }
        vTaskDelay(1 / portTICK_PERIOD_MS);

  }
}

void receiveCommands2(void *parameter)
{
  ESP_LOGI(TAG, "Receive 2 running on core: %i with priority: %i", xPortGetCoreID(), uxTaskPriorityGet(NULL));

  while ((1))
  {
    JsonDocument doc;

    DeserializationError error = deserializeJson(doc, Serial);
    // Remote.println("TEST");
    // ESP_LOGE(TAG, "test_esp_log");

    if (error)
    {
      ESP_LOGE(TAG, "deserializeJson() failed: %s", error.c_str());
    }
    else
    {
      String resp;
      bool dirB  = false;
      if (doc.containsKey("Dir"))
  {

     const char* dir = doc["Dir"];
       
        if( !strcmp(dir,"CW")){
          dirB = false;


        }
        else if(!strcmp(dir,"CCW")){

          dirB = true;


        }

  }

      if (doc.containsKey("Rotate"))
      {
        int pos = doc["Rotate"];
        
        ESP_LOGI(TAG, "Received Rotate command with value: %i", pos);
       struct TableController::tab_queue_message mess = {
            .command =TableController::tab_command::ROTATE ,
            .value = pos,
            .dir = dirB
            };

          xQueueSend(table.tab_command_queue, &mess, 1000 / portTICK_PERIOD_MS);

      resp = "Rotating";
      }
      else if (doc.containsKey("RotateTo"))
      {
         int val = doc["RotateTo"];
        ESP_LOGI(TAG, "Received RotateTo command with value: %i", val);
      struct  TableController::tab_queue_message mess = {
            .command = TableController::tab_command::ROTATE_TO,
            .value = val,
               .dir = dirB
            };
  
        xQueueSend(table.tab_command_queue, &mess, 1000 / portTICK_PERIOD_MS);
 
      resp = "Rotating to";

      }
       else if (doc.containsKey("Stop"))
      {
        ESP_LOGI(TAG, "Received Stop command");
      struct  TableController::tab_queue_message mess = {
            .command = TableController::tab_command::STOP,
            };
   
        xQueueSend(table.tab_command_queue, &mess, 1000 / portTICK_PERIOD_MS);
   
      resp = "Stopping";

      }
    
    resp.concat("\r\n");

    myPrint(resp);

    }
        vTaskDelay(1 / portTICK_PERIOD_MS);

  }
}




void setup()
{
  // put your setup code here, to run once:
  Serial.begin(115200);

  flash.begin("UUID", false);

  uuidS = flash.getString("uuid", "");
  if (uuidS.equals(""))

  {
    uint8_t uuid_array[16];
    ESPRandom::uuid4(uuid_array);
    uuidS = ESPRandom::uuidToString(uuid_array);
    flash.putString("uuid", uuidS);
  }

  flash.end();
delay(1000);
#ifdef BTSERIAL

 Remote.begin("Rotary Table");
#else
  Remote.begin(115200);

#endif
delay(1000);




  Remote.print("UUID is:");
  Remote.println(uuidS);


  ESP_LOGI(TAG, "Setup and loop running on core:  %i with priority: %i", xPortGetCoreID(),uxTaskPriorityGet(NULL));

  table.begin(IN1, IN2, IN3, IN4, SDA, SCL);

  xTaskCreatePinnedToCore(sendHeartBeat, "sendHeartbeat", 2048, NULL, 3, NULL, app_cpu);
  xTaskCreatePinnedToCore(receiveCommands, "receiveCommands", 2048, NULL, 2, NULL, app_cpu);
  xTaskCreatePinnedToCore(receiveCommands2, "receiveCommands2", 2048, NULL, 2, NULL, app_cpu);

}

void loop()
{
  ESP_LOGI(TAG, "Free heap memory [Bytes]: %i", xPortGetFreeHeapSize());
  // ESP_LOGI(TAG,"GPIO 15 state: %i | GPIO 02 state: %i",digitalRead(15),digitalRead(2));

  // ESP_LOGI(TAG, "Position: %i", mds.pos_linear);
  // ESP_LOGI(TAG, "State: %i", mds.state);
  // myPrint("ABC");
  // Serial.print("ABC");
  vTaskDelay(3000 / portTICK_PERIOD_MS);
  //   TableController::MDS_queue_message_t mds_queue_mess =
  //   {.command = MDS::command::LOWER,
  //     .value = 37};
  //   xQueueSend(mds.mds_command_queue,&mds_queue_mess,1000/portTICK_PERIOD_MS);

  // vTaskDelay(500/portTICK_PERIOD_MS);
}