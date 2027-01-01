#include <cassert>
#include <rt>
#include <cassert> // comment
#include <cass>
#include <cassert> /* comment B */
#include <cass> // second duplicate, see Issue 4724
#include <cassert>
#include <vector> // keep the explanation on the first include
#include <vector>
#include <array>
#include /* comment before the header */ <array>
#include <map>
#include <map>
#include <string>
#include <string> /* multi-line
                     comment */
#include <string>
#include "local.h"
# /* reason */ include "local.h"
#include "local.h"
#include "local.h" // also needed here
