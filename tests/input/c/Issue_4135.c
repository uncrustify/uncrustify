#define SET(f)           do (f) |= 1; while (0)
#define CALL(x)          do f(x); while (0)
#define ASSIGN(x)        do x = 1; while (0)
#define INDEX(a)         do a[1] = 0; while (0)
#define CHAIN(x)         do f(x)->g(x)[1](); while (0)
#define CAST(x)          do (void)(x); while (0); z(x)
#define EMPTY(x)         do; while (0)
#define ARGUMENT(x)      f(do g(x); while (0), 1)
#define IF(x)            do if (x) g(x); while (0)
#define IF_ELSE(x)       do if (x) g(x); else h(x); while (0)
#define IF_BRACES(x)     do if (x) { g(x); } else { h(x); } while (0)
#define FOR(x)           do for (i = 0; i < 3; i++) g(x); while (0)
#define WHILE(x)         do while (a(x)) g(x); while (0)
#define DO(x)            do do g(x); while (x); while (0)
#define DO_BRACES(x)     do { do g(x); while (x); } while (0)
#define BEGIN(x)         do g(x);
#define LINES(x)                                \
	do                                      \
	/* ; */                                 \
	g(x); /* while */                       \
	while (0)

void f()
{
	do (x)(); while (0);
}
