#pragma once
#include <vector>
#include <string>
#include <stack>
#include <map>
#include <functional>
#include <sstream>
#include "protocol.hpp"
#include "log.hpp"

using namespace mylog;

class calculator
{
public:
    Response Excute(const Request &req)
    {
        _Postfix_expression.clear();
        size_t i = 0;
        toRPN(normalize(req.get_string()), i);
        if (_Postfix_expression.size() == 0)
        {
            return Response();
        }

        {
            // debug
            std::stringstream ss;
            for (const auto &e : _Postfix_expression)
                ss << e << " ";
            LOG(loggrade::DEBUG) << "_postfix_expression is " << ss.str();
        }
        return Response(calculate());
    }

private:
    std::vector<std::string> _Postfix_expression;
    std::string normalize(std::string s)
    {
        std::string temp;
        for (char ch : s)
        {
            if (ch != ' ')
                temp += ch;
        }
        temp.swap(s);
        temp.clear();

        for (size_t i = 0; i < s.size(); i++)
        {
            if (s[i] == '-' && (i == 0 || !isdigit(s[i-1])))
            {
                temp += "0-";
            }
            else
                temp += s[i];
        }
        LOG(loggrade::DEBUG) << "normalize temp is" << temp;
        return temp;
    }

    // >0 no error, finish
    //==0 no error, not finish
    // <0 error
    int toRPN(const std::string &str, size_t &i)
    {
        std::stack<char> st; // 定义栈结构
        std::map<char, int> op = {{'+', 1}, {'-', 1}, {'*', 2}, {'/', 2}};
        // 定义优先级，规定int越大，优先级越高
        while (i < str.size())
        {
            if (isdigit(str[i]))
            {
                std::string num;
                while (i < str.size() && isdigit(str[i]))
                {
                    num += str[i++];
                }
                _Postfix_expression.push_back(num);
                //LOG(loggrade::DEBUG) << "push " <<num;
            }

            else if (str[i] == '(')
            {
                toRPN(str, ++i); // 递归处理括号
            }

            else if (str[i] == ')')
            {
                // 弹出所有运算符
                while (st.size())
                {
                    _Postfix_expression.push_back(std::string(1, st.top()));
                    //LOG(loggrade::DEBUG) << "push " << st.top();
                    st.pop();
                }
                ++i;
                return 0;
            }
            else if (op.count(str[i]) == 0)
            {
                // 非法符
                LOG(loggrade::ERROR) << "illegal symbol";
                return -1;
            }
            else
            {
                // 运算符
                if (st.empty() || op[str[i]] > op[st.top()])
                {
                    st.push(str[i++]);
                }
                else
                {
                    _Postfix_expression.push_back(std::string(1, st.top()));
                    //LOG(loggrade::DEBUG) << "push " <<st.top();
                    st.pop();
                }
            }
        }

        // 弹出所有运算符
        while (st.size())
        {
            _Postfix_expression.push_back(std::string(1, st.top()));
            //LOG(loggrade::DEBUG) << "push " <<st.top();
            st.pop();
        }
        return 1;
    }

    std::pair<double, int> calculate() // pair<result, code>
    {
        std::stack<double> st;

        std::map<std::string, std::function<std::pair<double, int>(double, double)>> op = {
            {"+", [](double x, double y) -> std::pair<double, int>
             { return {x + y, 0}; }},
            {"-", [](double x, double y) -> std::pair<double, int>
             { return {x - y, 0}; }},
            {"*", [](double x, double y) -> std::pair<double, int>
             { return {x * y, 0}; }},
            {"/", [](double x, double y) -> std::pair<double, int>
             { 
                    if(y == 0)
                        return {0, -3};
                    return {x / y, 0}; }}};
        for (auto &e : _Postfix_expression)
        {
            if (op.count(e))
            {
                double right = st.top();
                st.pop();
                double left = st.top();
                st.pop();
                auto temp = op[e](left, right);
                if (temp.second != 0)
                    return temp;
                st.push(temp.first);
            }
            else
            {
                st.push(std::stod(e));
            }
        }
        return {st.top(), 0};
    }
};