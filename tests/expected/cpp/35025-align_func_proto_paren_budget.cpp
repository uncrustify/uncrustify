// The constructors have their own line skip budget
class Budget
{
public:
    Budget();

    int first();

    explicit Budget(int a);

    unsigned long   second();
    Budget         (const Budget& o);
    int operator    *     (int x);
#ifdef B
    virtual int     print (int x) = 0;
#endif

    Budget& operator=     (const Budget& o);
};
