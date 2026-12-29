class Foo
{
	int Bar(int x)
	{
		switch (x)
		{
		case 1:
			goto case 2;
		case 2:
			return 1;
		case -3:
			goto case -4;
		case 3:
			goto case Name;
		default:
			throw new Exception();
		}
	}
}
