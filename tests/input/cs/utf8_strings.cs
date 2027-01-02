class C
{
	ReadOnlySpan<byte> a = "abc"u8;
	byte[] b = "GET "u8.ToArray();
	ReadOnlySpan<byte> c = @"C:\"U8;
	ReadOnlySpan<byte> d = """{"id":1}"""u8;
	ReadOnlySpan<byte> e = """
		{ "id":1 }
		"""u8;
	bool f = x is "a"or"b";
}
