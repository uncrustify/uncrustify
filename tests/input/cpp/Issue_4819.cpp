void newline_before_default_colon(int x)
{
   switch (x)
   {
   case 1
      : break;
   default
      : break;
   }
}

void comment_before_default_colon(int x)
{
   switch (x)
   {
   default // Keep the label across this comment and newline.
      : break;
   }
}

void multiline_comment_before_default_colon(int x)
{
   switch (x)
   {
   default /* A comment
              with a newline. */
      : break;
   }
}
