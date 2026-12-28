int foo(int a)
{
	int b = a + 1;

	b = a bitor 2;
	b = a bitand 0x0F;
	b = a xor 4;
	b = compl 5;
	if (b == 6)
	{
		throw 7;
	}
	throw -8;
}
