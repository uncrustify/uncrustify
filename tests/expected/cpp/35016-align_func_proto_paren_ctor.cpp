// The constructor declarations are aligned, not the constructor calls
class Duration
{
    explicit Duration             (long ns);
    __declspec(dllexport) Duration(int ms);
    [[nodiscard]] Duration        (char c);
    template <class T> Duration   (T t);
    long ns() const;
    const long neg = -Duration(1).ns();
    bool valid = neg && Duration(4).ns() > 0;
};
