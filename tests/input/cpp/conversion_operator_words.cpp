struct Foo
{
	operator unsigned int() const;
	operator const char *() const;
	operator const Bar &() const;
	operator unsigned long long();
	explicit operator bool() const;
};

Foo::operator unsigned int() const
{
	return x.operator unsigned int();
}
