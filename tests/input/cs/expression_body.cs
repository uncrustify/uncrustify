class ExpressionBody
{
    static int Same (int a) => a;

    static Point Origin (int a) => new Point { X = a, Y = 0 };

    static Point Mirror (Point p)
        => new Point
    {
        X = -p.X,
        Y = -p.Y,
    };

    IEnumerable<int> Positive (int a, int b) => new[] { a, b }
        .Where(x => x > 0);

    Func<int, int> Increment (int by) => x => { return x + by; };

    ExpressionBody(int value) => state = new State { Value = value };

    ExpressionBody(bool empty) => state = empty
        ? new State { Value = 0 }
        : null;

    ExpressionBody(long value) => state = value > 0
        ? State.From((object)value)
        : null;

    ExpressionBody(string text) : this(text.Length, x => { return x + 1; })
    {
        name = text;
    };

    ~ExpressionBody() => state = new State { Value = 0 };

    static ExpressionBody Create() => Wrap(new ExpressionBody(1), x => x + 1);

    void Statements()
    {
        First();
        Second();
    }

    static Point Block (int a)
    {
        Point Local (int b) => new Point { X = b, Y = a };
        return Local(a);
    };
}

struct Callbacks
{
    Callbacks(string text) => callback = () =>
    {
        First();
        Second();
    };
    int count;
}
