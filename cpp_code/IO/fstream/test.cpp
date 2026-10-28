#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

void test1()
{
    std::ofstream ofs("./log.txt", std::ios::out);
    if (!ofs.is_open())
    {
        std::cerr << "open error" << std::endl;
        abort();
    }
    ofs << "静夜思\n"
        << "  唐 李白\n"
        << "窗前明月光\n"
        << "疑是地上霜\n"
        << "举头望明月\n"
        << "低头思故乡\n";
    ofs.close();
    std::ifstream ifs("./log.txt", std::ios::in);
    if (!ifs.is_open())
    {
        std::cerr << "open error" << std::endl;
        abort();
    }
    int n = 0;
    while (ifs)
    {
        char ch = ifs.get();
        std::cout << ch;
        ++n;
    }
    std::cout << "_____________n == " << n << " ___________" << std::endl;
}

class A
{
    friend std::istream &operator>>(std::istream &in, A &a);
    friend std::ostream &operator<<(std::ostream &out, const A &a);
public:
    A() {}

private:
    char _ch[64];
    int _size;
};

std::istream &operator>>(std::istream &in, A &a)
{
    in >> a._ch >> a._size;
    return in;
}

std::ostream &operator<<(std::ostream &out,const A &a)
{
    out << a._ch <<" " << a._size << std::endl;
    return out;
}

void test2()
{
    std::stringstream stst;
    A aa;
    std::cin>>aa;
    stst << aa;
    std::cout<<stst.str()<<std::endl;
}

int main()
{
    //test1();
    test2();
    return 0;
}