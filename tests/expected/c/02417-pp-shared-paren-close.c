void a(int x)
{
#if FOO
  y = fun("foo",
#else
  y = fun("bar",
#endif
          x);
  g(1);
}


void b(int q)
{
  switch(q)
  {
    // comment
    case 0:
    {
      break;
    }
  }
}


void c(int x)
{
#if FOO
  y = fun("foo", h(1),
#elif BAR
  y = fun("bar", h(2),
#else
  y = fun("baz", h(3),
#endif
          h(x));
  g(h(1), 2);
}


void d(int q)
{
  switch(q)
  {
    // comment
    case 0:
    {
      break;
    }
  }
}


void e(int x)
{
#if FOO
  y = (1 +
#else
  y = fun(2 +
#endif
       x);
  g(1);
}


void f(int x)
{
#if FOO
  y = fun("foo",
#else
  g(2);
  y = fun("bar",
#endif
          x);
  g(1);
}


void h(int q)
{
  switch(q)
  {
    // comment
    case 0:
    {
      break;
    }
  }
}
