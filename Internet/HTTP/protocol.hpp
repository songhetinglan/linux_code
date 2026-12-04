#pragma once
#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <sstream>
#include <fstream>
#include <functional>
#include "log.hpp"
#include "lock.hpp"

namespace ph
{
    using namespace mylog;
    using load_t = std::function<void(const std::string &, const std::string &)>; // key, val
    const std::string ghttp_version = "HTTP/1.1";
    const std::string space = " ";
    const std::string glinesep = "\r\n";
    const std::string gheadersep = ": ";
    const std::string gurisep = "?";
    const std::string gsuffixsep = ".";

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

    // 工具类
    struct Util
    {
        // 读取Instr的一行字串返回，并删除Instr中读出的一行，若读到了空行，则返回分隔符
        static std::string Readline(std::string &instr, const std::string &newsletters_sep)
        {
            size_t pos = instr.find(newsletters_sep);
            if (pos == std::string::npos)
            {
                LOG(loggrade::WARNING) << "Not found";
                return std::string();
            }
            std::string line = instr.substr(0, pos);
            instr.erase(0, pos + newsletters_sep.size());
            if (line.empty())
                return newsletters_sep;
            return line;
        }

        static std::pair<std::vector<char>, int> ReadFile(const std::string &path)
        {
            std::ifstream in(path, std::ios::binary);
            if (!in.is_open())
            {
                return {std::vector<char>(), 404};
            }
            in.seekg(0, in.end);
            size_t filesize = in.tellg();
            in.seekg(0, in.beg);
            std::vector<char> content(filesize);
            in.read(content.data(), filesize);
            in.close();
            if (content.empty())
            {
                return {std::vector<char>(), 404};
            }
            return {content, 200};
        }

        static bool LoadFile(const std::string &file_path, const load_t &handler)
        {
            std::ifstream in(file_path);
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
                handler(key, val);
            }
            return true;
        }
    };

    class Config
    {
    public:
        static Config *instance(const std::string &code_path, const std::string &file_path,
                                const std::string &form_path)
        {
            if (_inst == nullptr)
            { // 双if判断，提高效率同时保证线程安全
                // 临界区
                ph::mutexgraud temp(_inst_lock);
                if (_inst == nullptr)
                {
                    // first
                    _inst = new Config(code_path, file_path, form_path);
                }
            }
            return _inst;
        }
        ~Config()
        {
        }

        std::unordered_map<int, std::string> get_code_table() const { return _code_table; }
        std::unordered_map<std::string, std::string> get_file_table() const { return _file_table; }
        std::unordered_map<std::string, std::string> get_form_table() const { return _form_table; }

    private:
        bool load(const std::string &code_path, const std::string &file_path, const std::string &form_path)
        {
            return LoadForm(form_path) && LoadCodeDesc(code_path) && LoadWebFile(file_path);
        }

        bool LoadForm(const std::string &form_path)
        {
            return Util::LoadFile(form_path, [this](const std::string &k, const std::string &v)
                                  { _form_table[k] = v; });
            // bool ret = Util::LoadFile(form_path, [this](const std::string &k, const std::string &v)
            //                    { _form_table[k] = v; });
            // if (ret)
            // {
            //     LOG(loggrade::DEBUG) << "loadform success #" << ret;
            //     return true;
            // }
            // return false;
        }

        bool LoadCodeDesc(const std::string &code_path)
        {
            return Util::LoadFile(code_path, [this](const std::string &k, const std::string &v)
                                  { _code_table[std::stoi(k)] = v; });
            // bool ret = Util::LoadFile(code_path, [this](const std::string &k, const std::string &v)
            //                    { _code_table[std::stoi(k)] = v; });
            // if(ret)
            // {
            //     LOG(loggrade::DEBUG) << "loadcode success #" << ret;
            //     return true;
            // }
            // return false;
        }

        bool LoadWebFile(const std::string &file_path)
        {
            return Util::LoadFile(file_path, [this](const std::string &k, const std::string &v)
                                  { _file_table[k] = v; });
            // bool ret = Util::LoadFile(file_path, [this](const std::string &k, const std::string &v)
            //                    { _file_table[k] = v; });
            // if(ret)
            // {
            //     LOG(loggrade::DEBUG) << "loadwebfile success #" << ret;
            //     return true;
            // }
            // return false;
        }
        Config(const std::string &code_path, const std::string &file_path,
               const std::string &form_path)
        {
            if (!load(code_path, file_path, form_path))
            {
                LOG(loggrade::ERROR) << "load error, please check your path! ";
            }
        };
        // 禁用拷贝，赋值
        Config &operator=(const Config &) = delete;
        Config(const Config &) = delete;
        // add singleton
        inline static Config *_inst = nullptr;
        inline static ph::mutex _inst_lock;

        std::unordered_map<int, std::string> _code_table;
        std::unordered_map<std::string, std::string> _file_table;
        std::unordered_map<std::string, std::string> _form_table;
    };

    class ConfigProtocol
    {
    public:
        std::string _default_page;
        std::string _wwwroot;
        std::string _page404;
        ConfigProtocol(Config *conf)
            : _code_table(conf->get_code_table()),
              _file_table(conf->get_file_table()),
              _form_table(conf->get_form_table())
        {
            _default_page = get_path("default");
            _wwwroot = get_path("wwwroot");
            _page404 = get_path("page404");
        }
        std::string get_path(const std::string &key, const std::string &def = "") const
        {
            return Get(_file_table, key, def);
        }

        std::string get_code_desc(int key, const std::string &def = "") const
        {
            return Get(_code_table, key, def);
        }

        std::string get_form(const std::string &key, const std::string &def = "") const
        {
            return Get(_form_table, key, def);
        }

    private:
        std::unordered_map<std::string, std::string> _form_table;
        std::unordered_map<int, std::string> _code_table;
        std::unordered_map<std::string, std::string> _file_table;
        template <class K, class Map>
        std::string Get(const Map &table, const K &key, const std::string &def = "") const
        {
            auto it = table.find(key);
            return it == table.end() ? def : it->second;
        }
    };
    // 请求报文
    class Request
    {
    public:
        Request(const ConfigProtocol &config) : _config(config) {}
        std::string get_raw_uri() const { return _raw_uri; }
        std::string get_target_path() const { return _target_path; }
        std::string get_method() const { return _method; }
        std::string get_suffix() const { return _suffix; }
        std::string get_args() const { return _args; }
        bool Deserialize(std::string &instr)
        {
            // 1. 解析请求行
            if (Parse_req_line(instr) == false)
                return false;
            LOG(loggrade::DEBUG) << "Parse reqline success:";
            LOG(loggrade::DEBUG) << "_method: " << _method;
            LOG(loggrade::DEBUG) << "_raw_uri: " << _raw_uri;
            LOG(loggrade::DEBUG) << "_version: " << _version;

            // 2. 解析请求报头
            if (Parse_req_kv(instr) == false)
                return false;

            // 3. 设置空行
            _blank_line = glinesep;

            // 4. 解析正文部分
            if (Parse_Dataline(instr) == false)
                return false;
            // 5. 检查参数是否解析
            check_args();
            return true;
        }
        void Debugprint() const
        {
            std::stringstream ss;
            ss << _method << " " << _raw_uri << " " << _version << glinesep;
            for (const auto &[k, v] : _header)
            {
                ss << k << gheadersep << v << glinesep;
            }
            ss << glinesep;
            std::string header = ss.str();
            header.append(_text.begin(), _text.end());
            std::cout << header;
        }
        ~Request() {}

    private:
        ConfigProtocol _config;
        void check_args()
        {
            if (_args.empty())
                _args = _text;
        }
        bool Parse_req_line(std::string &instr)
        {
            std::string req_line = Util::Readline(instr, glinesep);
            if (req_line.empty())
            {
                LOG(loggrade::ERROR) << "Incomplete headline";
                return false;
            }
            std::stringstream ss(req_line);
            if (!(ss >> _method >> _raw_uri >> _version))
            {
                LOG(loggrade::ERROR) << "parse req line failed";
                return false;
            }
            LOG(loggrade::DEBUG) << "uri is " << _raw_uri;
            if (_raw_uri == "/")
            {
                _raw_uri += _config._default_page;
            }
            if (!_raw_uri.empty() && _raw_uri[0] == '/')
            {
                _target_path = _config._wwwroot + _raw_uri;
            }
            if (_raw_uri == _config._default_page)
            {
                _target_path = _config._wwwroot + "/" + _raw_uri;
            }

            // 解析后缀, 尝试设置参数
            size_t arg_pos = _raw_uri.find(gurisep);
            if (arg_pos != std::string::npos)
            {
                _suffix = _raw_uri.substr(0, arg_pos);
                _args = _raw_uri.substr(arg_pos + gurisep.size());
                _raw_uri = _suffix; // 移除uri自带参数
            }
            else
            {
                _suffix = _raw_uri;
            }
            size_t suffix_pos = _suffix.rfind(gsuffixsep);
            if (suffix_pos == std::string::npos)
                _suffix = "";
            else
                _suffix = _suffix.substr(suffix_pos + gsuffixsep.size());
            return true;
        }

        bool Parse_req_kv(std::string &instr)
        {
            std::string kvline;
            while (true)
            {
                kvline = Util::Readline(instr, glinesep);
                if (kvline == glinesep)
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
                    size_t pos = kvline.find(gheadersep);
                    if (pos == std::string::npos)
                        return false;
                    std::string Key = kvline.substr(0, pos);
                    std::string Value = kvline.substr(pos + gheadersep.size());
                    _header.insert(std::make_pair(Key, Value));
                }
            }
        }

        bool Parse_Dataline(std::string &instr)
        {
            if (_header.count("Content-Length"))
            {
                size_t textsize = std::stoi(_header["Content-Length"]);
                if (textsize > instr.size())
                    return false;
                _text = instr.substr(0, textsize);
            }
            return true;
        }
        std::string _method;
        std::string _raw_uri;
        std::string _version;
        std::unordered_map<std::string, std::string> _header;
        std::string _blank_line;
        std::string _text;

        std::string _suffix;
        std::string _target_path;
        std::string _args;
    };

    // 应答报文
    class Response
    {
    public:
        Response(const ConfigProtocol &config) : _config(config), _version(ghttp_version), _code(-1),
                                                 _code_description("Not Init"), _blank_line(glinesep) {}
        ~Response() {}
        int get_code() const { return _code; }
        std::string get_text() const { return _text; }
        bool Serialize(std::string *outstr)
        {
            std::stringstream ss;
            ss << _version << space << _code << space << _code_description << glinesep;
            for (const auto &[k, v] : _header)
            {
                ss << k << gheadersep << v << glinesep;
            }
            ss << glinesep;
            std::string header = ss.str();
            outstr->assign(header.begin(), header.end());
            outstr->append(_text.begin(), _text.end());
            return true;
        }

        void set_code(int code)
        {
            _code = code;
            _code_description = _config.get_code_desc(_code);
        }
        void add_header(const std::string &key, const std::string &val)
        {
            _header.insert({key, val});
        }
        void set_text(const std::string &context, int code)
        {
            std::pair<std::vector<char>, int> page404;
            switch (code)
            {
            default:
                _text = "unknown";
                break;
            case 200:
                _text.append(context.begin(), context.end());
                break;
            case 404:
                page404 = Util::ReadFile(_config._page404);
                _text.assign(page404.first.begin(), page404.first.end());
                break;
            case 302:
                add_header("Location", context);
                break;
            }
        }

    private:
        ConfigProtocol _config; // 预加载的配置变量，包括分隔符，状态码描述表，文件路径等。

        std::string _version;          // http版本
        int _code;                     // 状态码
        std::string _code_description; // 状态码描述
        std::unordered_map<std::string, std::string> _header;
        std::string _blank_line;
        std::string _text;
    };

    using dynamic_t = std::function<void(ph::Request &, ph::Response &)>;

    class Protocol
    {
    public:
        Protocol(const ConfigProtocol &config) : _config(config) {}
        bool is_dynamic_server(const std::string &uri)
        {
            return _dylist.size() && _dylist.find(uri) != _dylist.end();
        }
        void Register(const std::string &uri, const dynamic_t &service)
        {
            _dylist[uri] = service;
        }

        // 粘包问题解决：
        //  return val:
        //> 0 no error, outstr != nullptr
        //==0 no error, outstr == nullptr
        //< 0 error
        int unpack(std::string &pack, std::string *http_outstr)
        {
            if (pack.size() == 0)
                return 0;
            if (http_outstr == nullptr)
                return -1;

            std::string target = glinesep + glinesep;
            size_t border = pack.find(target);
            if (border == std::string::npos)
                return 0;                               // 没读完头部，继续读
            size_t header_end = border + target.size(); // 正文起始位置
            std::string goal1 = "Content-Length";
            std::string goal2 = "Transfer-Encoding";
            size_t pos = pack.find(goal1);
            size_t total = header_end;
            if (pos == std::string::npos || pos >= header_end)
            { // 没有contentlength
              //...
              // 暂不考虑分块情况, 这里默认没有正文
            }

            else
            {
                std::string temp = pack.substr(pos + goal1.size() + gheadersep.size());
                // Content-Length: value\r\n
                size_t line_pos = temp.find(glinesep);
                size_t text_len = std::stoi(temp.substr(0, line_pos));
                // if (text_len != pack.size() - pos - temp.size() - goal1.size() - gheadersep.size())
                //     return 0;
                // size_t total = border + target.size() + text_len;
                total += text_len;
            }
            if (pack.size() < total)
                return 0;
            *http_outstr = pack.substr(0, total);
            pack.erase(0, total);
            return total;
        }

        std::string handlerHTTP(std::string &newsletters)
        {
            // 1. 保证报文的完整性
            while (true)
            {
                std::string req;
                // 解包
                int n = unpack(newsletters, &req);
                if (n < 0)
                {
                    LOG(loggrade::ERROR) << "unpack error";
                    return std::string();
                }
                else if (n == 0)
                {
                    LOG(loggrade::INFO) << "[" << req << "] is done.";
                    return req;
                }
                else
                {
                    // 2. 反序列化
                    Request http_req(_config);
                    if (http_req.Deserialize(req) != true)
                    {
                        LOG(loggrade::ERROR) << "deserialize error";
                        return std::string();
                    }

                    LOG(loggrade::DEBUG) << "deserialize success";

                    // 3. 根据请求，生成相应的应答
                    Response http_res(_config);

                    // 解析uri
                    std::string target = http_req.get_raw_uri();
                    LOG(loggrade::DEBUG) << "dynamic_uri is " << target;
                    if (is_dynamic_server(target))
                    {
                        // dynamic
                        _dylist[target](http_req, http_res);
                    }
                    else
                    {
                        // static
                        target = http_req.get_target_path();
                        LOG(loggrade::DEBUG) << "static_uri is" << target;
                        auto result = Util::ReadFile(target);
                        http_res.set_code(result.second);

                        // set text
                        std::string text(result.first.begin(), result.first.end());
                        http_res.set_text(text, http_res.get_code());
                    }

                    // set headline
                    http_res.add_header("Connection", "keep-alive");
                    http_res.add_header("Content-Length", std::to_string(http_res.get_text().size()));
                    http_res.add_header("Content-Type", _config.get_form(http_req.get_suffix()));
                    std::string outstr;
                    if (http_res.Serialize(&outstr) != true)
                    {
                        LOG(loggrade::ERROR) << "serialize error";
                        return std::string();
                    }
                    return outstr;
                }
            }
        }

        ~Protocol() = default;

    private:
        ConfigProtocol _config;
        std::unordered_map<std::string, dynamic_t> _dylist;
    };

};