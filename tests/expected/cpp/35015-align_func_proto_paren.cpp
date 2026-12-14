// The names and the open parenthesis; the constructors in their own group
class Shape
{
public:
    Shape         ();
    explicit Shape(int sides);
    double area      () const;
    bool   operator==(const Shape& o) const;
    T*     get<T>    (int i);
    void   move      (int dx,
                      int dy);
};

// A parenthesis on the next line is only in the group of the names
int
     Hide
    (int a);
char Key  (int a);
long Value(int a);
