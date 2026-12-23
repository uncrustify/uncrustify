class SwitchExpressions
{
    public State PerformOperation(Operation command) =>
        command switch
        {
            Operation.SystemTest => RunDiagnostics(),
            Operation.Start when ready => StartSystem(),
            Operation.Stop => StopSystem(),
            Operation.Reset => ResetToReady(),
            _ => throw new ArgumentException("Invalid enum value for command", nameof(command)),
        };

    static Point Transform(Point point) => point switch
    {
        { X: 0, Y: 0 } => new Point(0, 0),
        { X: var x, Y: var y } when x < y => new Point(x + y, y),
        { X: var x, Y: var y } when x > y => new Point(x - y, y),
        { Next: { X: 1, Next: { } } } => throw new ArgumentException("nested", nameof(point)),
        { X: var x, Y: _ } => new Point(2 * x, 0)
    };

    static double Area(object shape) => shape switch
    {
        Circle c => Math.PI * c.Radius * c.Radius,
        Shapes.Square { Side: 0 } => 0,
        Shapes.Square s => s.Side * s.Side,
        Shapes.Square[] all => all.Sum(Area),
        { Parent.Name: "none" } => 1,
        _ => throw new ArgumentException("unknown", nameof(shape)),
    };

    static bool Compare(Operator op, int a, int b) => op switch
    {
        Operator.Less => a < b,
        Operator.Greater => a > b,
        Operator.Equal when (a == b) => true,
        _ => false,
    };

    static string RockPaperScissors(string first, string second)
        => (first, second) switch
        {
            ("rock", "paper") => "paper wins",
            ("rock", _) => "rock wins",
            (_, _) => "tie"
        };

    SwitchExpressions(int value) => code = value switch { 0 => 1, _ => 2 };

    SwitchExpressions(double value) => state = new State
    {
        Value = value switch { 0 => 1, _ => 2 }
    };

    SwitchExpressions(string text) : this(text switch { "a" => 1, _ => 2 }, x => x + 1)
    {
        name = text;
    };

    ~SwitchExpressions() => code = code switch
    {
        0 => 1,
        _ => 2,
    };

    int Property => code switch { 0 => 1, _ => 2 };

    int @switch { get; set; }

    static string Classify(int n)
    {
        return n switch
        {
            < 0 => "negative",
            0 => "zero",
            > 0 and < 10 => "small",
            >= 10 and <= 99 => "medium",
            _ => "large",
        };
    }

    static bool IsWarm(Color color)
    {
        return color switch
        {
            Color.Red or Color.Orange => true,
            Color.Blue => false,
            _ => false,
        };
    }

    void Declarations(object value)
    {
        size = value switch
        {
            string text => text.Length,
            List<int> list => list.Count,
            Func<int> get => () =>
            {
                int i = get(),
                    j = 2;
                return i * j;
            },
            _ => 0,
        };
        int m = 1,
            n = 2;
    }

    async Task<int> Calls(int a)
    {
        var code = await Get(a) switch { 0 => 1, _ => 2 };
        Run(async () => await Get(a) switch { 0 => 1, _ => 2 });
        var sorted = from i in list orderby Get(i) switch { 0 => 1, _ => 2 } select i;
        var query = from i in list
                    select Get(i) switch { 0 => 1, _ => 2 };
        return await Get(a) switch
        {
            0 => code,
            _ => 2,
        };
    }

    void Contexts(int a, int b)
    {
        var product = a * b switch
        {
            0 => a switch
            {
                1 => 2,
                _ => default,
            },
            int n when n > 3 => n > 5 ? n : 5,
            _ => throw new ArgumentOutOfRangeException(),
        };
        Func<int, string> name = x => x switch
        {
            0 => "zero",
            _ => "other",
        };
        Console.WriteLine(a switch
        {
            0 => "zero",
            _ => "other",
        }, b);
        Console.WriteLine(a.Length switch { 0 => "zero", _ => "other" });
        if (a > b)
            a = b switch { 0 => 1, _ => 2 };
        else
            b = a switch // comment
            {
                // first
                0 => 1,
                _ => 2,
            };
        var compact = (a)switch{0=>1,_=>2};
        var pragma = a switch
#pragma warning disable CS8509
        {
            0 => 1,
        };
        var list = new List<object>
        {
            name ?? throw new ArgumentNullException(nameof(name)),
            a,
            b,
        };
    }

    int Statement(int a)
    {
        switch (a)
        {
        case 0:
            return a switch { 0 => 1, _ => 2 };
        case int n when n > 3:
            a++;
            break;
        default:
            break;
        };
        return a;
    }
}
