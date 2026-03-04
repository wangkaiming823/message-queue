// 写一个友元函数的测试代码
#include <iostream>
using namespace std;

class A {
public:
    void print() {
        cout << "A::print()" << endl;
    }
};

class B {
public:
    void print() {
        cout << "B::print()" << endl;
    }
};

void friendPrint(A& a) {    
    a.print();
}

int main() {
    A a;
    B b;
    friendPrint(a);
    friendPrint(b);
    return 0;
}