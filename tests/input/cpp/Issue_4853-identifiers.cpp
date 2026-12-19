struct Module;
Module *module = nullptr;
int import = 0;

void load(Module *module, int import);

struct Flags
{
    unsigned module : 4;
    unsigned import : 4;
};

int chosen = import ?
import : 0;

int pick(int x)
{
    switch (x)
    {
    case 1:
        goto module;
    default:
        break;
    }
module:
    load(module, import);
import:
    return x ? import : module != nullptr;
}
