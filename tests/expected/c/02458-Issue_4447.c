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
}
