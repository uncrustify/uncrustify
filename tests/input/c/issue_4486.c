#define MY_COOL_MACRO(x) \
    do { \
        a_multiline_function_call_inside_macro( \
            (x), \
            1, \
            2, \
            3 \
        ); \
    } while (0)

int main(int argc, char **argv)
{
    MY_COOL_MACRO(1234);
    a_multiline_function_call_outside_macro(
        1,
        2,
        3
    );
    return 0;
}
