#include <rt>
#include <cassert> // comment
#include <cassert> /* comment B */
#include <cass> // second duplicate, see Issue 4724
#include <vector> // keep the explanation on the first include
#include /* comment before the header */ <array>
#include <map>
#include <string> /* multi-line
                     comment */
# /* reason */ include "local.h"
#include "local.h" // also needed here
