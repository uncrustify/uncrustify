struct S
{
	operator std::string&();
	operator std::string*();
	operator std::string**() const;
	operator const std::string&() const;
	operator a::b::Foo*&();
	operator std::vector<int>::iterator&();
	operator std::map<int, a::b>&() const;
	operator std::function<void(int)>::type&();
	operator std::array<int, (3)>::iterator&();
	operator std::map<int, T>::iterator&();
	explicit operator std::string&();
};

S::operator std::string&()
{
	return s;
}

std::string getPath() const
{
	return getAttribute("path").operator std::string&();
}

void f()
{
	a = x.operator std::string&();
	a = x.operator std::string*();
	a = x->operator std::string**();
	a = x.operator const std::string&();
	a = x.operator std::string&() & b;
	a = x.operator std::string*() * (b);
	x.operator std::string&();

	// still arithmetic
	a = x.operator+(y) & (z);
	a = n::b & (c);
	a = n::b * (c);
	g(&X::operator+, b * (c));
	g(&X::operator(), n & (m));
	g(&S::operator(), this, n * (m));
	h(&S::operator bool, count * (size), 1);
	h(&S::operator bool, count & (~mask), 1);
	h(&S::operator bool, a * b);
}

template<class T, class U> auto z = combine(&T::operator(), flags & (mask));
