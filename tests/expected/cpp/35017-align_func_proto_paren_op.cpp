// Operator names that look like pointer operators, with the star and amp styles
struct Vec
{
    Vec  & operator+=(const Vec& o);
    Vec    operator* (double k) const;
    Vec  * operator->();
    double dot       (const Vec& o) const;
    explicit Vec(int);
    Vec() : Vec(0) {}
};
