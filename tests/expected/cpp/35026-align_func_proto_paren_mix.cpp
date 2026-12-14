// With align_mix_var_proto, the names are aligned as variables, not the parentheses
struct S
{
    int      a /* c */(int);
    unsigned b(int);
    void set(bool b){ m = 1; }
};
