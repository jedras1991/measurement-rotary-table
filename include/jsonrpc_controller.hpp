#ifndef JSONRPC_CONTROLLER_H_
#define JSONRPC_CONTROLLER_H_
#include <string>
#include <unordered_map>
#include "ArduinoJson.h"
class JsonRpcServer
{

public:
    static const char *jsonrpc_req_topic;
    static const char *jsonrpc_resp_topic;

    enum err_codes
    {
        PARSE_ERROR = -32700,
        INVALID_REQUEST = -32600,
        METHOD_NOT_FOUND = -32601,
        INVALID_PARAMS = -32602,
        INTERNAL_ERROR = -32603
    };

    static inline std::unordered_map<int, std::string> code_mes_map =
        {
            {-32700, std::string("Parse error")},
            {-32600, std::string("Invalid Request")},
            {-32601, std::string("Method not found")},
            {-32602, std::string("Invalid params")},
            {-32603, std::string("Internal error")}

    };
    static inline const char *jsonrpc_ver = "2.0";

    struct RequestObject
    {

        std::string jsonrpc;
        std::string method;
        JsonVariantConst params;
        unsigned int id;
        void convertFromJson(JsonVariantConst src, RequestObject &dst);
    };

    struct ErrorObject
    {
    public:
        std::string data;
        void setCode(int c);
        bool convertToJson(const ErrorObject &src, JsonVariant dst);

        int code;
        std::string message;
    };
    struct ResponseObject
    {
    public:
        std::string jsonrpc;
        std::string result;
        ErrorObject error;
        int id;
        bool null_id = false;
        bool convertToJson(const ResponseObject &src, JsonVariant dst);
        bool success = false;
    };

    using jsonrpc_cb_t = ResponseObject (*)(RequestObject reqObj);

    using jsonrpc_send_cb_t = void (*)(String str);

    JsonRpcServer();
    void registerProcedure(std::string procName, jsonrpc_cb_t cb);
    void processRequest(char *data);
    void processRequest(Stream &serial);

    void setSendFun(jsonrpc_send_cb_t fun);

private:
    void respond(ResponseObject respObj);
    std::unordered_map<std::string, jsonrpc_cb_t> cb_map;
    jsonrpc_send_cb_t sendFun;
};

extern JsonRpcServer rpc_server;

#endif