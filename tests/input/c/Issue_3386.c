int f(void)
{
    _Pragma("P2");}

void g(int n)
{
    int i;
    _Pragma("omp parallel for") for (i = 0; i < n; i++) { h(i); }
    if (n) _Pragma("P3") h(n);
    h(0);
    _Pragma("message(\"a)\")")}

void k(void)
{
    __pragma(warning(push)) __pragma(warning(disable: 4127)) h(1); __pragma(warning(pop))}

#define M(x) _Pragma("P4") x; _Pragma("P5")

int last;
