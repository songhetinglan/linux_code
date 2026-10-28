#pragma once
#include<iostream>
#include<fstream>
#include<string>
#include<unordered_map>
#include"log.hpp"

using namespace mylog;
static std::string default_path = "./dict.txt";
static std::string sep = ": ";

class Dictary
{
public:
    Dictary(const std::string &dic_path = default_path)
    :_dic_path(dic_path){  InitLoad(); }
    ~Dictary(){}
    std::string translate(const std::string &word)
    {
        auto it = _dict.find(word);
        if(it!=_dict.end())
        {
            return it->second;
        }
        else
        {
            return word;
        }

    }
private:
    void InitLoad()
    {
        std::fstream in(_dic_path);
        if(!in.is_open())
        {
            LOG(loggrade::FATAL)<<"open " << _dic_path << "failure!";
            exit(6);
        }
        std::string line;
        while(std::getline(in, line))
        {
            LOG(loggrade::INFO) << "load " << line << " success!";
            auto pos = line.find(sep);
            if(pos == std::string::npos)
            {
                LOG(loggrade::WARNING) << "format " << line << " error!";
                continue;
            }
            std::string key = line.substr(0, pos);//[)
            std::string value = line.substr(pos + sep.size());
            _dict.insert(std::make_pair(key, value));
        }
        in.close();
        LOG(loggrade::INFO) << "load done....";
    }
    std::string _dic_path;
    std::unordered_map<std::string, std::string> _dict;
};