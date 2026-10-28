#pragma once
#include <iostream>
#include <string>
#include <sstream>
#include <functional>
#include <jsoncpp/json/json.h>
#include "log.hpp"

using namespace mylog;
const std::string gsep = "\r\n";
// 自定义协议

// 请求报文
class Request
{
public:
    Request() {}
    Request(const std::string &exp) : _Infix_expression(exp) {}
    std::string get_string() const { return _Infix_expression; }
    void set_string(const std::string &str) { _Infix_expression = str; }
    bool Serialize(std::string *outstr)
    {
        Json::Value root;
        root["exp"] = _Infix_expression;

        // Json::StreamWriterBuilder wbuilder;
        // std::unique_ptr<Json::StreamWriter>w_ptr(wbuilder.newStreamWriter());

        // std::stringstream ss;
        // w_ptr->write(root, &ss);
        //*outstr = ss.str();
        Json::FastWriter fwrite;
        *outstr = fwrite.write(root);
        return true;
    }
    bool Deserialize(std::string &instr)
    {
        Json::Reader reader;
        Json::Value root;

        bool parseok = reader.parse(instr, root);
        if (!parseok)
        {
            LOG(loggrade::ERROR) << "parse error";
            return false;
        }
        _Infix_expression = root["exp"].asString();
        return true;
    }
    ~Request() {}

private:
    std::string _Infix_expression;
};

// 应答报文
class Response
{
public:
    Response() : _result(0), _code(-1) {}
    Response(double result, int code) : _result(result), _code(code) {}
    Response(const std::pair<double, int> &pa) : _result(pa.first), _code(pa.second) {}
    ~Response() {}
    double get_result() const { return _result; }
    int get_code() const { return _code; }
    bool Serialize(std::string *outstr)
    {
        Json::Value root;
        root["result"] = _result;
        root["code"] = _code;

        // Json::StreamWriterBuilder wbuilder;
        // std::unique_ptr<Json::StreamWriter>w_ptr(wbuilder.newStreamWriter());

        // std::stringstream ss;
        // w_ptr->write(root, &ss);
        //*outstr = ss.str();
        Json::FastWriter fwrite;
        *outstr = fwrite.write(root);
        return true;
    }
    bool Deserialize(std::string &instr)
    {
        Json::Reader reader;
        Json::Value root;
        bool parseok = reader.parse(instr, root);
        if (!parseok)
        {
            LOG(loggrade::ERROR) << "parse error";
            return false;
        }

        _result = root["result"].asDouble();
        _code = root["code"].asInt();
        return true;
    }

private:
    double _result;
    int _code; // 状态码
};

using task_handler_t = std::function<Response(const Request &)>;
using response_handler_t = std::function<void(const Response &)>;

class Protocol
{
public:
    Protocol(task_handler_t handler) : _version("1.0"),
                                       _server_handler(handler), _client_handler(nullptr) {}
    Protocol(response_handler_t handler) : _version("1.0"),
                                           _server_handler(nullptr), _client_handler(handler) {}
    std::string packet(const std::string &json_instr)
    {
        //{...} -> len\r\n{...}\r\n
        std::stringstream ss;
        ss << json_instr.size() << gsep << json_instr << gsep;
        return ss.str();
    }
    // len\r\n{...}\r\n
    // len\r\n{...}\r\nlen\r\n{...}\r\nlen\r\n{...}\r\n
    // len\r
    // le
    // return val:
    //> 0 no error, outstr != nullptr
    //==0 no error, outstr == nullptr
    //< 0 error
    int unpack(std::string &pack, std::string *json_outstr)
    {
        if (pack.size() == 0)
            return 0;
        if (json_outstr == nullptr)
            return -1;

        size_t pos = pack.find(gsep);
        if (pos == std::string::npos)
            return 0;
        std::string lenstr = pack.substr(0, pos);
        int len = stoi(lenstr);
        size_t total = lenstr.size() + len + 2 * gsep.size();
        if (total > pack.size())
            return 0;
        *json_outstr = pack.substr(pos + gsep.size(), len);
        pack.erase(0, total);
        return len;
    }


    std::string Client_pack(std::string &inbuff)
    {
        Request req(inbuff);
        std::string json_out;
        if(req.Serialize(&json_out) != true)
        {
            LOG(loggrade::ERROR) << "serialize error";
            return std::string();
        }

        return packet(json_out);
    }


    int Client_Parse(std::string &inbuff)
    {
        if(_client_handler == nullptr)
            return -1;
        while (true)
        {
            std::string json_str;
            // 解包
            int n = unpack(inbuff, &json_str);
            if (n < 0)
            {
                LOG(loggrade::ERROR) << "unpack error";
                return n;
            }
            else if (n == 0)
            {
                //LOG(loggrade::INFO) << "[" << inbuff << "] is done.";
                return n;
            }
            else
            {
                // 得到一个完整的报文, 反序列化
                Response resp;
                if (resp.Deserialize(json_str) != true)
                {
                    LOG(loggrade::ERROR) << "deserialize error";
                    return -3;
                }

                //处理报文
                _client_handler(resp);
            }
        }
    }

    // len\r\n{...}\r\nlen\r\n{...}\r\nlen\r\n{...}\r\n
    // 循环解析，直至空串。
    // len\r
    // 不解析

    std::string Server_Parse(std::string &inbuff)
    {
        if (_server_handler == nullptr)
            return std::string();
        std::string ret;
        while (true)
        {
            std::string json_str;
            // 解包
            int n = unpack(inbuff, &json_str);
            if (n < 0)
            {
                LOG(loggrade::ERROR) << "unpack error";
                return std::string();
            }
            else if (n == 0)
            {
                LOG(loggrade::INFO) << "[" << inbuff << "] is done.";
                return ret;
            }
            else
            {
                // 得到一个完整的报文, 反序列化
                Request req;
                if (req.Deserialize(json_str) != true)
                {
                    LOG(loggrade::ERROR) << "deserialize error";
                    return std::string();
                }

                LOG(loggrade::DEBUG) << "deserialize success, json str is " << json_str;

                // 3. 任务处理
                Response res;

                res = _server_handler(req);

                // 4. 检验是否正确计算
                if (res.get_code() == -3)
                {
                    LOG(loggrade::WARNING) << "calc error, div 0 !";
                }

                // 5. 序列化
                std::string result;
                if (res.Serialize(&result) == false)
                {
                    LOG(loggrade::ERROR) << "serialize error";
                    return std::string();
                }

                // 6.封包
                ret += packet(result);
            }
        }
    }
    ~Protocol() = default;

private:
    std::string _version;
    task_handler_t _server_handler;
    response_handler_t _client_handler;
};