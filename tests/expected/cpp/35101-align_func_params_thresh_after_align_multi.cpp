class Foo
{
public:
explicit Foo(int    a,
             double b);
unsigned long long int size(int x);
void                   set(int         a,
                           double      b,
                           const char *c);
static Foo *           make(int    a,
                            double b);
virtual ~Foo();
};
