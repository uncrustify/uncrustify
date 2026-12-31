#define TEST_F(x, y) void x##y()

// The endif must not get empty lines before it
TEST_F(foo, t1)
{
#ifdef FOO42
   {
      const int j = 2;
   }
#endif
}


TEST_F(foo, t2)
{
}
