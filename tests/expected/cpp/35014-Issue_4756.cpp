template<typename T>
struct Inline : Base<T,
                    const T> {};

struct Split
    : Base<int,
          double> {};

namespace Nested
{
    struct Derived : Base<int,
                         double> {};
}
