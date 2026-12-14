#define LOOP(...) for (int i = 0; i < N; ++i)

void X::A()
{
    if (B)
        LOOP(args) {
            f();
        }
}
