void f(int a, int b, int c)
{
	if (a)
		return;
	if (b)
		g();
	else
		return;
	for (;;)
		return;
	while (c)
		return;
	if (a) /* comment */
		return;
	if (b)
		g();
	else /* comment */
		return;
	for (;;) /* comment */
		return;
	while (c) /* comment */
		return;
}
