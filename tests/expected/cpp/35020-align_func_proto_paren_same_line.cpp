// A constructor or a typedef before a function on the same line
struct S
{
    S  (int a); int x2(int b);
    long longer  (int c);
};


struct A { typedef int T; T get  (); };
struct B { B  (); };
