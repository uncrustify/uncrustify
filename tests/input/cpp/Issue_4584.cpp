Test::Test()
{
    run(
        /*comment
           comment*/);
}

void f()
{
    x = 1 /* a
    b */;
    y = 2;
}

#define MULTI_COMMENT_LAST(x) \
/* multi-line
   comment */ x+1
