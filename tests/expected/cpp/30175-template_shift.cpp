// a shift inside parentheses does not close a template
template<typename T, int I, int J = (I >> 2)>
void f(T t);

template<int N, bool B = (N >> 1) == 2, class V = std::vector<std::vector<int> > >
struct A {};

template<class T, class = std::enable_if_t<(sizeof(T) >> 2) == 1> >
void g(T t);

// templates opened inside parentheses are still closed there
template<class T, class U = decltype(foo<std::vector<std::set<T> > >(0))>
void h();

template<class R = std::function<void (std::vector<std::vector<int> >)> >
struct B {};
