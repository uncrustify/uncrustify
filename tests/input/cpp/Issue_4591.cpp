OPERATOR(Xor, +=)
OPERATOR(Shl, <<=)
OPERATOR(=, Assign)
#define SET(a, b) ((a)=(b))
void f(int a, int b)
{
    a+=b;
    SET(a, b);
}
