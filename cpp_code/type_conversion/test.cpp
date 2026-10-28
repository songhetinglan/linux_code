#include <iostream>
#include <vector>

class A
{
public:
    A(int a) : _a(a) {}
    virtual int f() { return _a; }
    int _a;
};

class B : public A
{
public:
    B(int a, int b) : A(a), _b(b) {}
    int f() { return _b; }
    int _b;
};

void testptr(A *a);
void testref(A &a);

int main()
{
    volatile const int val = 0;
    // const int val = 0;
    int *pval = (int *)&val;
    *pval = 3;
    std::cout << "*pval = " << *pval << ", val = " << val << std::endl;

    // 1. static_cast<>
    double d = 3.14159;
    int a = static_cast<int>(d);
    int &&p = static_cast<int &&>(d);

    // 2. reinterpret_cast<>
    int *pa = reinterpret_cast<int *>(a);
    // std::cout<< "*pa = " << *pa <<std::endl;  //Segmentation fault

    // 3. const_cast<>, 用于const T -> T, 要加volatile, 否则可能会出问题
    // volatile const int y = 0;
    const int y = 0;
    int *py = const_cast<int *>(&y);
    *py = 1;
    std::cout << "*py = " << *py << ", y = " << y << std::endl;

    // 4. dynamic_cast<>, 用于用于将基类的指针或者引用安全的转换成派生类的指针或者引用。
    // 如果基类的指针或者引用时指向派生类对象的，则转换回派生类指针或者引用时可以成功的，
    // 如果基类的"指针"指向基类对象，则转换失败返回nullptr，
    // 如果基类的"引用"指向基类对象，则转换失败，抛出bad_cast异常。
    // 其次dynamic_cast要求基类必须是多态类型，也就是基类中必须有虚函数。
    // 因为dynamic_cast是运行时通过虚表中存储的type_info判断基类指针指向的是基类对象还是派生类对象。

    A aa(6);
    B bb(1, 3);
    testptr(&bb);
    testptr(&aa);
    testref(bb);
    //testref(aa);


    //RTTI的英文全称是"Runtime Typeldentification"，中文称为"运行时类型识别"，
    //它指的是程序在运行的时候才确定需要用到的对象是什么类型的。
    //用于在运行时(而不是编译时)获取有关对象的信息。
    //dynamic_cast和typeid(e)就是很好的例子
    //注意：typeid不一定是RTTI，当运算对象不属于类类型或者是一个不包含任意虚函数的类时，
    //typeid在编译时就确定了，定义了至少一个虚函数才会在运行时确定
    std::vector<int> v;
    v.emplace_back(3);
    std::cout<<typeid(int).name()<<std::endl;
    //i
    std::cout<<typeid(v).name()<<std::endl;
    //St6vectorIiSaIiEE
    std::cout<<typeid(v.end()).name()<<std::endl;
    //N9__gnu_cxx17__normal_iteratorIPiSt6vectorIiSaIiEEEE
    std::cout<<typeid(v.size()).name()<<std::endl;
    //m
    std::cout<<typeid(aa).name()<<std::endl;
    //1A
    std::cout<<typeid(&aa).name()<<std::endl;
    //P1A

    B* ptrb = new B(1,6);
    A* ptra = (A*)ptrb;

    if(typeid(*ptrb) == typeid(B))
    {
        std::cout<<"typeid(*ptrb) == typeid(B)"<<std::endl;
    }

    //RTTI
    if(typeid(*ptra) == typeid(B))
    {
        std::cout<<"typeid(*ptra) == typeid(B)"<<std::endl;
    }

    //非RTTI
    if(typeid(ptra) == typeid(ptrb))
    {
        std::cout<<"typeid(ptra) == typeid(ptrb)"<<std::endl;
    }


    return 0;
}

void testptr(A *a)
{
    //B *ptr1 = (B *)a; // 风险
    B* ptr1 = dynamic_cast<B*>(a);
    if (ptr1)
    {
        std::cout << ptr1->_a << std::endl;
        std::cout << ptr1->_b << std::endl;
    }
    else
        std::cout<<"ptr1 is nullptr"<<std::endl;
}

void testref(A &a)
{
    //B &ptr1 = (B &)a; // 风险
    B& ptr1 = dynamic_cast<B&>(a);
    try
    {
        std::cout << ptr1._a << std::endl;
        std::cout << ptr1._b << std::endl;
    }
    catch(const std::exception& e)
    {
        std::cout<<e.what()<<std::endl;
    }
}