// Single-line functions: the braces are aligned after the parenthesis
struct Base
{
    int value;
    explicit Base(int v) : value(v) {}
};
class Derived : public Base
{
    int count;
public:
    ~Derived();
    Derived () : Derived(0)             {}
    Derived (int v) : Base(v), count(v) {}
    Derived (double d);
    int  value() const { return count; }
    void reset()       { count = 0; }
};
Derived::Derived (double d) : Base(static_cast<int>(d)), count(0) {}
Derived::~Derived()                                               {}
