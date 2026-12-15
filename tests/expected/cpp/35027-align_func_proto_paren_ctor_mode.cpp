// The constructors with the other functions (1) or not aligned (2)
struct Counter
{
             Counter()                  {}
    explicit Counter(long v) : value(v) {}
    int      get    () const            { return value; }

             Counter(int v);

    void     reset  ()                  { value = 0; }
    int value;
};
struct S
{
         S(); int bb();
    long a();
         S(char c);
};
