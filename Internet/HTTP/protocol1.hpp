#pragma once
#include <iostream>
#include <string>
#include <unordered_map>
#include <sstream>
#include <fstream>
#include <functional>
#include "log.hpp"

using namespace mylog;

const std::string gfile_path = "./profile.ini";
const std::string code_desc_path = "./code_desc.txt";

const std::string gsep = "\r\n";
const std::string space = " ";
const std::string headersep = ": ";
const std::string ghttp_version = "HTTP/1.1";
const std::string default_page = "index.html";
const std::string g_wwwroot = "./default_root";
const std::string g_page404 = g_wwwroot + "/404.html";
const std::string g_code_desc = "./code_desc.ini";
// http协议

/*优化点：
1. 数据粘包问题的解决
3. 对正文部分的加载，要适配二进制情况
*/

// 去除字符串的空白字符
static std::string trim(const std::string &s)
{
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos)
        return ""; // 全是空白
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

class Config
{
public:
    static Config *instance()
    {
        if (_inst == nullptr)
        { // 双if判断，提高效率同时保证线程安全
            // 临界区
            ph::mutexgraud temp(_inst_lock);
            if (_inst == nullptr)
            {
                // first
                _inst = new Config();
            }
        }
        return _inst;
    }
    ~Config()
    {
        if (_inst)
        { // 双if判断，提高效率同时保证线程安全
            // 临界区
            ph::mutexgraud temp(_inst_lock);
            if (_inst)
            {
                delete _inst;
                _inst = nullptr;
            }
        }
    }

    bool load(const std::string &code_path, const std::string &file_path)
    {
        return LoadCodeDesc(code_path) && LoadFile(file_path);
    }

    bool LoadCodeDesc(const std::string &path)
    {
        std::ifstream in(path);
        if (!in.is_open())
            return false;
        std::string line;
        while (std::getline(in, line))
        {
            // 跳过空行和注释
            if (line.empty() || line[0] == '#')
                continue;
            auto pos = line.find('=');
            if (pos == std::string::npos)
                continue;
            std::string key = trim(line.substr(0, pos));
            std::string val = trim(line.substr(pos + 1));
            _code_table[std::stoi(key)] = val;
        }
        return true;
    }

    bool LoadFile(const std::string &path)
    {
        std::ifstream in(path);
        if (!in.is_open())
            return false;
        std::string line;
        while (std::getline(in, line))
        {
            // 跳过空行和注释
            if (line.empty() || line[0] == '#')
                continue;
            auto pos = line.find('=');
            if (pos == std::string::npos)
                continue;
            std::string key = trim(line.substr(0, pos));
            std::string val = trim(line.substr(pos + 1));
            _file_table[key] = val;
        }
        return true;
    }

    std::string get_path(const std::string &key, const std::string &def = "") const
    {
        auto it = _file_table.find(key);
        return it == _file_table.end() ? def : it->second;
    }

    std::string get_code_desc(int key, const std::string &def = "") const
    {
        auto it = _code_table.find(key);
        return it == _code_table.end() ? def : it->second;
    }

private:
    Config(const std::string& code_path = code_desc_path, const std::string &file_path = gfile_path)
    { 
        if(!load(code_path, file_path))
        {
            LOG(loggrade::ERROR) << "load error, please check your path! ";  
        }  
    };
    // 禁用拷贝，赋值
    Config &operator=(const Config &) = delete;
    Config(const Config &) = delete;
    // add singleton
    static Config *_inst;
    static ph::mutex _inst_lock;

    std::unordered_map<int, std::string> _code_table;
    std::unordered_map<std::string, std::string> _file_table;
};

// 工具类
struct Util
{
    // 读取Instr的一行字串返回，并删除Instr中读出的一行，若读到了空行，则返回分隔符
    static std::string Readline(std::string &instr)
    {
        size_t pos = instr.find(gsep);
        if (pos == std::string::npos)
        {
            LOG(loggrade::WARNING) << "Not found";
            return std::string();
        }
        std::string line = instr.substr(0, pos);
        instr.erase(0, pos + gsep.size());
        if (line.empty())
            return gsep;
        return line;
    }

    static std::pair<std::string, int> ReadFile(const std::string &path)
    {
        std::ifstream in(path);
        std::string content;
        if (!in.is_open())
        {
            return {std::string(), 404};
        }
        std::string temp;
        while (std::getline(in, temp))
            content += temp;
        in.close();
        if (content.empty())
        {
            return {std::string(), 404};
        }
        return {content, 200};
    }
};

// 请求报文
class Request
{
public:
    Request() {}
    std::string get_uri() const { return _uri; }
    bool Deserialize(std::string &instr)
    {
        // 1. 解析请求行
        if (Parse_req_line(instr) == false)
            return false;
        LOG(loggrade::DEBUG) << "Parse reqline success:";
        LOG(loggrade::DEBUG) << "_method: " << _method;
        LOG(loggrade::DEBUG) << "_uri: " << _uri;
        LOG(loggrade::DEBUG) << "_version: " << _version;

        // 2. 解析请求报头
        if (Parse_req_kv(instr) == false)
            return false;

        // 3. 设置空行
        _blank_line = gsep;

        // 4. 解析正文部分
        if (Parse_Dataline(instr) == false)
            return false;
        return true;
    }
    ~Request() {}

private:
    bool Parse_req_line(std::string &instr)
    {
        std::string req_line = Util::Readline(instr);
        if (req_line.empty())
        {
            LOG(loggrade::ERROR) << "Incomplete headline";
            return false;
        }
        std::stringstream ss(req_line);
        ss >> _method >> _uri >> _version;
        if (_uri == "/")
        {
            _uri += default_page;
        }
        _uri = g_wwwroot + _uri;
        return true;
    }

    bool Parse_req_kv(std::string &instr)
    {
        std::string kvline;
        while (true)
        {
            kvline = Util::Readline(instr);
            if (kvline == gsep)
            {
                LOG(loggrade::DEBUG) << "headline success";
                return true;
            }
            else if (kvline.empty())
            {
                LOG(loggrade::WARNING) << "headline NULL";
                return true;
            }
            else
            {
                size_t pos = kvline.find(headersep);
                if (pos == std::string::npos)
                    return false;
                std::string Key = kvline.substr(0, pos);
                std::string Value = kvline.substr(pos + headersep.size());
                _header.insert(std::make_pair(Key, Value));
            }
        }
    }

    bool Parse_Dataline(std::string &instr)
    {
        return true;
    }
    std::string _method;
    std::string _uri;
    std::string _version;
    std::unordered_map<std::string, std::string> _header;
    std::string _blank_line;
    std::string _text;
};

// 应答报文
class Response
{
public:
    Response() : _flag(LoadCodeDesc(g_code_desc)), _version(ghttp_version), _code(-1),
                 _code_description("Not Init"), _blank_line(gsep) {}
    Response(Request &req) : _flag(LoadCodeDesc(g_code_desc)),
                             _version(ghttp_version), _blank_line(gsep) { setting(req); }
    ~Response() {}
    int get_code() const { return _code; }
    bool Serialize(std::string *outstr)
    {
        std::stringstream ss;
        ss << _version << space << _code << space << _code_description << gsep;
        for (const auto &[k, v] : _header)
        {
            ss << k << headersep << v << gsep;
        }
        ss << _blank_line << _text;
        *outstr = ss.str();
        return true;
    }

private:
    static bool LoadCodeDesc(const std::string &path)
    {
        std::ifstream in(path);
        if (!in.is_open())
            return false;
        std::string line;
        while (std::getline(in, line))
        {
            // 跳过空行和注释
            if (line.empty() || line[0] == '#')
                continue;
            auto pos = line.find('=');
            if (pos == std::string::npos)
                continue;
            std::string key = trim(line.substr(0, pos));
            std::string val = trim(line.substr(pos + 1));
            _table[std::stoi(key)] = val;
        }
        return true;
    }

    void set_text(const std::string &context, int code)
    {
        switch (code)
        {
        default:
            _text = "unknown";
            break;
        case 200:
            _text = context;
            break;
        case 404:
            _text = Util::ReadFile(g_page404).first;
        }
    }

    bool setting(Request &req)
    {
        if (!_flag)
            return false;
        std::string target = req.get_uri();
        auto result = Util::ReadFile(target);
        _code = result.second;
        _code_description = _table[_code];

        // set headline
        //...

        // set text
        set_text(result.first, _code);
    }

    // 状态码-描述
    bool _flag;
    inline static std::unordered_map<int, std::string> _table;

    std::string _version;          // http版本
    int _code;                     // 状态码
    std::string _code_description; // 状态码描述
    std::unordered_map<std::string, std::string> _header;
    std::string _blank_line;
    std::string _text;
};

using task_handler_t = std::function<Response(const Request &)>;
using response_handler_t = std::function<void(const Response &)>;

class Protocol
{
public:
    Protocol(task_handler_t handler) : _server_handler(handler), _client_handler(nullptr) {}
    Protocol(response_handler_t handler) : _server_handler(nullptr), _client_handler(handler) {}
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
    int unpack(std::string &pack, std::string *http_outstr)
    {
        if (pack.size() == 0)
            return 0;
        if (http_outstr == nullptr)
            return -1;

        size_t pos = pack.find(gsep);
        if (pos == std::string::npos)
            return 0;
        std::string lenstr = pack.substr(0, pos);
        int len = stoi(lenstr);
        size_t total = lenstr.size() + len + 2 * gsep.size();
        if (total > pack.size())
            return 0;
        *http_outstr = pack.substr(pos + gsep.size(), len);
        pack.erase(0, total);
        return len;
    }

    std::string handlerHTTP(std::string &req)
    {
        // 1. 保证报文的完整性
        //...

        // 2. 反序列化
        Request http_req;
        if (http_req.Deserialize(req) != true)
        {
            LOG(loggrade::ERROR) << "deserialize error";
            return std::string();
        }

        LOG(loggrade::DEBUG) << "deserialize success";

        // 3. 根据请求，生成相应的应答
        Response http_res(http_req);
        std::string outstr;
        if (http_res.Serialize(&outstr) != true)
        {
            LOG(loggrade::ERROR) << "serialize error";
            return std::string();
        }
        return outstr;
    }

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
    task_handler_t _server_handler;
    response_handler_t _client_handler;
};