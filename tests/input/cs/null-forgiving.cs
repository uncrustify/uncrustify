#nullable enable
using System.Linq;

class NullableSpacing
{
    void Func() {}
    static void Func(string? first, string? second = null) {}
    static void Example(NullableSpacing? Test, string? value, string?[] items, bool flag)
    {
        Test!.Func();
        Func(null!);
        Func(value !.Trim(), items[0] !);
        Func(value !, value !?.Trim());
        string? copy = value !;
        string?[] copies = {value !, value !};
        bool negate = !flag;
        bool pattern = flag is (not !(false));
        var q = from a in new[] {flag} join b in new[] {flag} on !a equals !(b) select !a;
    }
}
