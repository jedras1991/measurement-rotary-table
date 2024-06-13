#include "jsonrpc_controller.hpp"

static const char *TAG = "JSON_RPC";

void JsonRpcServer::registerProcedure(std::string procName, jsonrpc_cb_t cb)
{
    cb_map[procName] = cb;
    return;
};

void JsonRpcServer::ErrorObject::setCode(int c)
{
    code = c;
    message = code_mes_map[c];
};

JsonRpcServer::JsonRpcServer(){

};

void JsonRpcServer::setSendFun(jsonrpc_send_cb_t fun)
{

    sendFun = fun;
};

void JsonRpcServer::processRequest(char *data)
{
    RequestObject reqObj;
    ResponseObject respObj;
    const unsigned int capacity = 512;
    DynamicJsonDocument doc(capacity);

    DeserializationError err = deserializeJson(doc, data);

    if (err)
    {
        ESP_LOGE(TAG, "deserializeJson() failed with code %s", err.f_str());
        ErrorObject errObj;
        errObj.setCode(err_codes::PARSE_ERROR);
        errObj.data.clear();
        respObj.error = errObj;
        respObj.jsonrpc = jsonrpc_ver;
        respObj.result.clear();
        respObj.null_id = true;

        respond(respObj);
        return;
    }

    reqObj = doc.as<RequestObject>();

    // check id

    if (!doc["id"].is<int>() && !doc["id"].is<short>() && !doc["id"].is<long>() && !doc["id"].is<long long>() && !doc["id"].is<const char *>() && !doc["id"].isNull())
    {
        ESP_LOGE(TAG, "id not valid!");
        ErrorObject errObj;
        errObj.setCode(err_codes::INVALID_REQUEST);
        errObj.data.clear();
        respObj.error = errObj;
        respObj.jsonrpc = jsonrpc_ver;
        respObj.result.clear();
        respObj.null_id = true;

        respond(respObj);
        return;
    }
    reqObj.id = doc["id"];
    ESP_LOGI(TAG, "id: %d ", reqObj.id);

    // check jsonrpc
    ESP_LOGI(TAG, "version: %s", reqObj.jsonrpc.c_str());
    if (strcmp(reqObj.jsonrpc.c_str(), jsonrpc_ver) != 0)
    {
        ESP_LOGE(TAG, "jsonrpc version not valid!");
        ErrorObject errObj;
        errObj.setCode(err_codes::INVALID_REQUEST);
        errObj.data.clear();
        respObj.error = errObj;
        respObj.jsonrpc = jsonrpc_ver;
        respObj.result.clear();
        respObj.id = reqObj.id;

        respond(respObj);

        return;
    }

    // check method available
    ESP_LOGI(TAG, "method: %s", reqObj.method.c_str());
    if (cb_map.find(reqObj.method) == cb_map.end())
    {
        ESP_LOGE(TAG, "method not present!");
        ErrorObject errObj;
        errObj.setCode(err_codes::METHOD_NOT_FOUND);
        errObj.data.clear();
        respObj.error = errObj;
        respObj.jsonrpc = jsonrpc_ver;
        respObj.result.clear();
        respObj.id = reqObj.id;

        respond(respObj);

        return;
    }

    respObj = cb_map[reqObj.method](reqObj);
    respond(respObj);
    return;
}

void JsonRpcServer::processRequest(Stream &serial)
{
    RequestObject reqObj;
    ResponseObject respObj;
    const unsigned int capacity = 512;
    DynamicJsonDocument doc(capacity);

    DeserializationError err = deserializeJson(doc, serial);

    if (err)
    {
        ESP_LOGE(TAG, "deserializeJson() failed with code %s", err.f_str());
        ErrorObject errObj;
        errObj.setCode(err_codes::PARSE_ERROR);
        errObj.data.clear();
        respObj.error = errObj;
        respObj.jsonrpc = jsonrpc_ver;
        respObj.result.clear();
        respObj.null_id = true;

        respond(respObj);
        return;
    }

    reqObj = doc.as<RequestObject>();

    // check id

    if (!doc["id"].is<int>() && !doc["id"].is<short>() && !doc["id"].is<long>() && !doc["id"].is<long long>() && !doc["id"].is<const char *>() && !doc["id"].isNull())
    {
        ESP_LOGE(TAG, "id not valid!");
        ErrorObject errObj;
        errObj.setCode(err_codes::INVALID_REQUEST);
        errObj.data.clear();
        respObj.error = errObj;
        respObj.jsonrpc = jsonrpc_ver;
        respObj.result.clear();
        respObj.null_id = true;

        respond(respObj);
        return;
    }
    reqObj.id = doc["id"];
    ESP_LOGI(TAG, "id: %d ", reqObj.id);

    // check jsonrpc
    ESP_LOGI(TAG, "version: %s", reqObj.jsonrpc.c_str());
    if (strcmp(reqObj.jsonrpc.c_str(), jsonrpc_ver) != 0)
    {
        ESP_LOGE(TAG, "jsonrpc version not valid!");
        ErrorObject errObj;
        errObj.setCode(err_codes::INVALID_REQUEST);
        errObj.data.clear();
        respObj.error = errObj;
        respObj.jsonrpc = jsonrpc_ver;
        respObj.result.clear();
        respObj.id = reqObj.id;

        respond(respObj);

        return;
    }

    // check method available
    ESP_LOGI(TAG, "method: %s", reqObj.method.c_str());
    if (cb_map.find(reqObj.method) == cb_map.end())
    {
        ESP_LOGE(TAG, "method not present!");
        ErrorObject errObj;
        errObj.setCode(err_codes::METHOD_NOT_FOUND);
        errObj.data.clear();
        respObj.error = errObj;
        respObj.jsonrpc = jsonrpc_ver;
        respObj.result.clear();
        respObj.id = reqObj.id;

        respond(respObj);

        return;
    }

    respObj = cb_map[reqObj.method](reqObj);
    respond(respObj);
    return;
}

void JsonRpcServer::respond(ResponseObject respObj)
{
    ESP_LOGI(TAG, "Responding");

    DynamicJsonDocument doc(512);
    doc.set(respObj);
    char output[128];
    serializeJson(doc, output);

    ESP_LOGI(TAG, "JSON is: %s", output);
    sendFun(output);
};

void convertFromJson(JsonVariantConst src, JsonRpcServer::RequestObject &dst)
{
    dst.jsonrpc = src["jsonrpc"].as<std::string>();
    dst.method = src["method"].as<std::string>();
    dst.params = src["params"];
}

bool convertToJson(const JsonRpcServer::ResponseObject &src, JsonVariant dst)
{

    dst["jsonrpc"] = src.jsonrpc;
    if (src.success)
    {
        dst["result"] = src.result;
    }
    else
    {
        dst["error"] = src.error;
    }

    if (src.null_id)
        dst["id"] = nullptr;
    else
        dst["id"] = src.id;
    return true;
}

bool convertToJson(const JsonRpcServer::ErrorObject &src, JsonVariant dst)
{

    dst["code"] = src.code;
    dst["message"] = src.message;
    if (!src.data.empty())
        dst["data"] = src.data;
    return true;
}

JsonRpcServer rpc_server;