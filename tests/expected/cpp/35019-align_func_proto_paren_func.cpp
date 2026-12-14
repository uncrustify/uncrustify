// Single-line functions without align_single_line_brace: their braces are not aligned
struct Counter
{
    int  get  () const { return value; }
    void reset() { value = 0; }
    void clear() {
    }


    long capacity() const;
};
