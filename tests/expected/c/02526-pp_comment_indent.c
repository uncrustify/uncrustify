#define INCREMENT(x) \
        do { \
          /* Macro	body. */ \
          ++(x); \
        } while (0)

void increment(int *x)
{
	/* Function body. */
	++(*x);
}
