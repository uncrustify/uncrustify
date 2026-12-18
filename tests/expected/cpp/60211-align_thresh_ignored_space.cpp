// The padding after 'operator', '*' and '&' (kept by sp_* = ignore) must not
// change the groups on the next run
struct Shape
{
	bool operator       ==(const Shape&) const;
	void                lone(Foo);
	[[deprecated]] void legacy();
};

struct Ptr
{
	long double *       q(const Shape&) const;
	long double &       r(const Shape&) const;
	void                lone(Foo);
	[[deprecated]] void legacy();
};
