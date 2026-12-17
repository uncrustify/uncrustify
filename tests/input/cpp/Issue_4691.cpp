#define TEST_F(x, y) void x##y()

TEST_F(bar, t1)
{
   {
      const int j = 2;
   }
   // This comment must not get empty lines before it
}


TEST_F(bar, t2)
{
}
