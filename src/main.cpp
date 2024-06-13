#include <Arduino.h>
#include <map>
#include <stdlib.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <ESPRandom.h>
#include "table_controller.hpp"
#include "BluetoothSerial.h"
#include "jsonrpc_controller.hpp"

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

#define BTSERIAL ;

#ifdef BTSERIAL
BluetoothSerial Remote;
#else
HardwareSerial Remote = Serial;
#endif

#define myPrint(x) \
  Remote.print(x); \
  Serial.print(x);

#define myPrintln(x) \
  Remote.println(x); \
  Serial.println(x);

void parseJson(DeserializationError error, JsonDocument &doc);

std::string command;

Preferences flash;

String uuidS;

JsonRpcServer rpc;

JsonRpcServer::ResponseObject rotateCb(JsonRpcServer::RequestObject req)
{
  JsonRpcServer::ResponseObject obj;
  obj.id = req.id;

  obj.jsonrpc = JsonRpcServer::jsonrpc_ver;
  bool dirB = false;

  if (!req.params.containsKey("Dir"))
  {

    obj.success = false;
    obj.error.setCode(JsonRpcServer::err_codes::INVALID_PARAMS);
    obj.error.data = "Direction not found!";
    return obj;
  }
  const char *dir = req.params["Dir"];

  if (!strcmp(dir, "CW"))
  {
    dirB = false;
  }
  else if (!strcmp(dir, "CCW"))
  {

    dirB = true;
  }
  else
  {

    obj.success = false;
    obj.error.setCode(JsonRpcServer::err_codes::INVALID_PARAMS);
    obj.error.data = "Direction not valid!";
    return obj;
  }

  if (!req.params.containsKey("Val"))
  {

    obj.success = false;
    obj.error.setCode(JsonRpcServer::err_codes::INVALID_PARAMS);
    obj.error.data = "Value not found!";
    return obj;
  }

  int pos = req.params["Val"];

  if (pos > 360 || pos < 0)
  {

    obj.success = false;
    obj.error.setCode(JsonRpcServer::err_codes::INVALID_PARAMS);
    obj.error.data = "Value out of range!";
    return obj;
  }

  ESP_LOGI(TAG, "Received Rotate command with value: %i", pos);
  struct TableController::tab_queue_message mess = {
      .command = TableController::tab_command::ROTATE,
      .value = pos,
      .dir = dirB};

  xQueueSend(table.tab_command_queue, &mess, 1000 / portTICK_PERIOD_MS);
  obj.result = "Rotate OK";
  obj.success = true;
  return obj;
}

JsonRpcServer::ResponseObject rotateToCb(JsonRpcServer::RequestObject req)
{
  JsonRpcServer::ResponseObject obj;
  obj.id = req.id;

  obj.jsonrpc = JsonRpcServer::jsonrpc_ver;
  bool dirB = false;

  if (!req.params.containsKey("Dir"))
  {

    obj.success = false;
    obj.error.setCode(JsonRpcServer::err_codes::INVALID_PARAMS);
    obj.error.data = "Direction not found!";
    return obj;
  }
  const char *dir = req.params["Dir"];

  if (!strcmp(dir, "CW"))
  {
    dirB = false;
  }
  else if (!strcmp(dir, "CCW"))
  {

    dirB = true;
  }
  else
  {

    obj.success = false;
    obj.error.setCode(JsonRpcServer::err_codes::INVALID_PARAMS);
    obj.error.data = "Direction not valid!";
    return obj;
  }

  if (!req.params.containsKey("Pos"))
  {

    obj.success = false;
    obj.error.setCode(JsonRpcServer::err_codes::INVALID_PARAMS);
    obj.error.data = "Position not found!";
    return obj;
  }
  int pos = req.params["Pos"];

  if (pos > 360 || pos < 0)
  {

    obj.success = false;
    obj.error.setCode(JsonRpcServer::err_codes::INVALID_PARAMS);
    obj.error.data = "Position out of range!";
    return obj;
  }
  ESP_LOGI(TAG, "Received Rotate command with value: %i", pos);
  struct TableController::tab_queue_message mess = {
      .command = TableController::tab_command::ROTATE_TO,
      .value = pos,
      .dir = dirB};

  xQueueSend(table.tab_command_queue, &mess, 1000 / portTICK_PERIOD_MS);
  obj.result = "RotateTo OK";
  obj.success = true;
  return obj;
}

JsonRpcServer::ResponseObject stopCb(JsonRpcServer::RequestObject req)
{
  JsonRpcServer::ResponseObject obj;
  obj.id = req.id;
  obj.result = "Stop OK";
  obj.success = true;
  obj.jsonrpc = JsonRpcServer::jsonrpc_ver;

  ESP_LOGI(TAG, "Received Stop command");
  struct TableController::tab_queue_message mess = {
      .command = TableController::tab_command::STOP,
  };

  xQueueSend(table.tab_command_queue, &mess, 1000 / portTICK_PERIOD_MS);

  return obj;
}

JsonRpcServer::ResponseObject constRotCb(JsonRpcServer::RequestObject req)
{
  JsonRpcServer::ResponseObject obj;
  obj.id = req.id;

  obj.jsonrpc = JsonRpcServer::jsonrpc_ver;
  bool dirB = false;

  if (!req.params.containsKey("Dir"))
  {

    obj.success = false;
    obj.error.setCode(JsonRpcServer::err_codes::INVALID_PARAMS);
    obj.error.data = "Direction not found!";
    return obj;
  }

  const char *dir = req.params["Dir"];

  if (!strcmp(dir, "CW"))
  {
    dirB = false;
  }
  else if (!strcmp(dir, "CCW"))
  {

    dirB = true;
  }
  else
  {

    obj.success = false;
    obj.error.setCode(JsonRpcServer::err_codes::INVALID_PARAMS);
    obj.error.data = "Direction not valid!";
    return obj;
  }

  ESP_LOGI(TAG, "Received ConstantRot command");
  struct TableController::tab_queue_message mess = {
      .command = TableController::tab_command::CONSTANT_ROTATE,

      .dir = dirB};

  xQueueSend(table.tab_command_queue, &mess, 1000 / portTICK_PERIOD_MS);
  obj.result = "ConstantRot OK";
  obj.success = true;
  return obj;
}

JsonRpcServer::ResponseObject getPosCb(JsonRpcServer::RequestObject req)
{
  JsonRpcServer::ResponseObject obj;
  obj.id = req.id;
  obj.result = std::to_string(table.pos_angular);
  obj.success = true;
  obj.jsonrpc = JsonRpcServer::jsonrpc_ver;

  ESP_LOGI(TAG, "Received GetPos command");

  return obj;
}

void receiveCommands(void *parameter)
{
  ESP_LOGI(TAG, "Receive running on core: %i with priority: %i", xPortGetCoreID(), uxTaskPriorityGet(NULL));

  while ((1))
  {

    if (Remote.available())
      rpc.processRequest(Remote);
    vTaskDelay(1 / portTICK_PERIOD_MS);
  }
}

void receiveCommands2(void *parameter)
{
  ESP_LOGI(TAG, "Receive 2 running on core: %i with priority: %i", xPortGetCoreID(), uxTaskPriorityGet(NULL));

  while ((1))
  {

    if (Serial.available())
      rpc.processRequest(Serial);

    vTaskDelay(1 / portTICK_PERIOD_MS);
  }
}

void my_send(String str)
{

  myPrint(str);
}

void setup()
{
  // put your setup code here, to run once:

  rpc.setSendFun(my_send);
  rpc.registerProcedure("Rotate", rotateCb);
  rpc.registerProcedure("RotateTo", rotateToCb);
  rpc.registerProcedure("Stop", stopCb);
  rpc.registerProcedure("ConstantRot", constRotCb);
  rpc.registerProcedure("GetPos", getPosCb);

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

  Remote.begin("Rotary Table 0");
#else
  Remote.begin(115200);

#endif
  delay(1000);

  Remote.print("UUID is:");
  Remote.println(uuidS);

  ESP_LOGI(TAG, "Setup and loop running on core:  %i with priority: %i", xPortGetCoreID(), uxTaskPriorityGet(NULL));

  table.begin(IN1, IN2, IN3, IN4, SDA, SCL);

  // xTaskCreatePinnedToCore(sendHeartBeat, "sendHeartbeat", 2048, NULL, 3, NULL, app_cpu);
  xTaskCreatePinnedToCore(receiveCommands, "receiveCommands", 2048 * 3, NULL, 2, NULL, app_cpu);
  xTaskCreatePinnedToCore(receiveCommands2, "receiveCommands2", 2048 * 3, NULL, 2, NULL, app_cpu);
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